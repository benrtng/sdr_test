#
# XSCT script to launch sdr_test on ZynqMP via JTAG (no Vitis GUI)
#
# Usage:
#   xsct launch_xsct.tcl [-project_dir <path>] [-bit_file <path>] [-elf_file <path>] [-fsbl_file <path>] [-skip_fpga <0|1>]
#
# Examples:
#   xsct launch_xsct.tcl -skip_fpga 1
#   xsct launch_xsct.tcl -project_dir /home/sdr/new_workspace/sdr_test -skip_fpga 0
#

# ---------- Default Paths & Options ----------
set PROJECT_DIR "/home/sdr/ws_anno/sdr_test"
set BIT_FILE  ""
set ELF_FILE  ""
set FSBL_FILE "/home/sdr/ws_anno/cpu_anno/export/cpu_anno/sw/cpu_anno/boot/fsbl.elf"
set SKIP_FPGA 0

# ---------- Parse Command Line Arguments ----------
for {set i 0} {$i < [llength $argv]} {incr i} {
    set arg [lindex $argv $i]
    switch -exact -- $arg {
        "-project_dir" {
            incr i
            set PROJECT_DIR [lindex $argv $i]
        }
        "-bit_file" {
            incr i
            set BIT_FILE [lindex $argv $i]
        }
        "-elf_file" {
            incr i
            set ELF_FILE [lindex $argv $i]
        }
        "-fsbl_file" {
            incr i
            set FSBL_FILE [lindex $argv $i]
        }
        "-skip_fpga" {
            incr i
            set SKIP_FPGA [lindex $argv $i]
        }
        default {
            puts "WARNING: Unknown argument '$arg'"
            puts "Usage: xsct launch_xsct.tcl \[-project_dir path\] \[-bit_file path\] \[-elf_file path\] \[-fsbl_file path\] \[-skip_fpga 0|1\]"
            exit 1
        }
    }
}

# Resolve dependent paths if they weren't explicitly provided via flags
if {$BIT_FILE == ""} {
    set BIT_FILE "$PROJECT_DIR/_ide/bitstream/YunSDR_iqx8400.bit"
}
if {$ELF_FILE == ""} {
    set ELF_FILE "$PROJECT_DIR/Debug/sdr_test.elf"
}

puts "=== Configuration ==="
puts "PROJECT_DIR : $PROJECT_DIR"
puts "BIT_FILE    : $BIT_FILE"
puts "ELF_FILE    : $ELF_FILE"
puts "FSBL_FILE   : $FSBL_FILE"
puts "SKIP_FPGA   : $SKIP_FPGA"
puts "=====================\n"

# ---------- Connect to hw_server ----------
connect
after 500

puts "=== Available targets ==="
targets

if {$SKIP_FPGA} {
    # ===== QUICK RELAUNCH: just reset processor and reload ELF =====
    # No system reset — keeps existing bitstream and PS init intact
    puts "=== Quick relaunch (SKIP_FPGA=1) ==="
    targets -set -nocase -filter {name =~ "*A53*#0"}
    rst -processor
    after 500

    puts "=== Downloading ELF: $ELF_FILE ==="
    dow $ELF_FILE
    after 500

    puts "=== Starting application ==="
    con
} else {
    # ===== FULL LAUNCH: system reset + FPGA + FSBL + app =====

    # ---------- Step 1: Reset entire system, clears PL ----------
    puts "=== Step 1: System reset ==="
    targets -set -nocase -filter {name =~ "*PSU*"}

    # Force JTAG boot mode (CRL_APB BOOT_MODE_USER)
    mwr 0xff5e0200 0x0100
    after 100

    rst -system
    after 1000

    # ---------- Step 2: Program FPGA ----------
    puts "=== Step 2: Programming FPGA: $BIT_FILE ==="
    puts "    (this may take 10-30s, no progress indicator) ..."
    set t0 [clock seconds]
    fpga $BIT_FILE
    puts "    FPGA programmed in [expr {[clock seconds] - $t0}]s"
    after 2000

    # ---------- Step 3: Run FSBL to initialize PS ----------
    puts "=== Step 3: Loading FSBL ==="
    targets -set -nocase -filter {name =~ "*A53*#0"}
    rst -processor
    after 200
    dow $FSBL_FILE

    # Set breakpoint at XFsbl_Exit and run FSBL
    bpadd -addr &XFsbl_Exit
    con

    # Wait for FSBL to hit XFsbl_Exit (timeout 30s)
    set timeout 30000
    set start [clock milliseconds]
    set hit 0
    while {!$hit && ([clock milliseconds] - $start) < $timeout} {
        after 500
        set state [state]
        if {[string match "*Stopped*" $state] || [string match "*Breakpoint*" $state]} {
            set hit 1
        }
    }
    if {!$hit} {
        puts "WARNING: FSBL did not reach XFsbl_Exit within timeout"
        stop
    }
    bpremove -all
    puts "=== FSBL complete ==="

    # ---------- Step 4: Reset and suspend A53 #0 ----------
    puts "=== Step 4: Reset processor ==="
    targets -set -nocase -filter {name =~ "*A53*#0"}
    rst -processor
    after 500

    # ---------- Step 5: Download app ELF and run ----------
    puts "=== Step 5: Downloading ELF: $ELF_FILE ==="
    dow $ELF_FILE
    after 500

    puts "=== Starting application ==="
    con
}

puts "=== Launch complete. Application is running. ==="
puts "    Connect to UART to see output."
puts "    Ctrl+C or 'disconnect' to detach."