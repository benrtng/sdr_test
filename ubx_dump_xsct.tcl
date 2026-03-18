###############################################################################
# UBX Golden Configuration Extractor — XSCT (JTAG) version
#
# Talks directly to the Zynq UltraScale+ PS UART1 hardware registers over
# JTAG to poll the u-blox NEO-M8N.  No Linux or Python needed on the target.
#
# Prerequisites:
#   - Board powered on, firmware has run (UART1 already configured at 9600)
#   - JTAG connected via Digilent adapter
#
# Usage in XSCT console:
#   source /home/sdr/ws_anno/sdr_test/ubx_dump_xsct.tcl
#
# Or from shell:
#   xsct /home/sdr/ws_anno/sdr_test/ubx_dump_xsct.tcl
###############################################################################

# ── ZynqMP PS UART1 register addresses ──────────────────────────────────────
# If your board is Zynq-7000 (not UltraScale+), change to 0xE0001000
set UART_BASE  0xFF010000
set UART_CR    [format 0x%X [expr {$UART_BASE + 0x00}]]  ;# Control Register
set UART_MR    [format 0x%X [expr {$UART_BASE + 0x04}]]  ;# Mode Register
set UART_IDR   [format 0x%X [expr {$UART_BASE + 0x0C}]]  ;# Interrupt Disable
set UART_BRGR  [format 0x%X [expr {$UART_BASE + 0x18}]]  ;# Baud Rate Generator
set UART_RXTOUT [format 0x%X [expr {$UART_BASE + 0x1C}]] ;# RX Timeout
set UART_SR    [format 0x%X [expr {$UART_BASE + 0x2C}]]  ;# Channel Status
set UART_FIFO  [format 0x%X [expr {$UART_BASE + 0x30}]]  ;# TX/RX FIFO
set UART_BDIV  [format 0x%X [expr {$UART_BASE + 0x34}]]  ;# Baud Rate Divider

# Status register bits
set SR_TXFULL  0x10   ;# bit 4
set SR_TXEMPTY 0x08   ;# bit 3
set SR_RXEMPTY 0x02   ;# bit 1

# ── Connect to board ────────────────────────────────────────────────────────
puts "Connecting to board via JTAG..."
connect

# List available targets so user can verify
puts "Available targets:"
puts [targets]

# Select Cortex-A53 #0  (adjust filter if your board differs)
# For Zynq-7000 use: targets -set -filter {name =~ "*Cortex-A9*#0*"}
if {[catch {targets -set -filter {name =~ "*Cortex-A53*#0*"}} err]} {
    puts "Could not find Cortex-A53 #0, trying ARM core #1..."
    targets -set -filter {name =~ "*A53*"} -index 0
}
puts "Selected target: [targets -filter {name =~ "*A53*"}]"

# Stop the processor so firmware doesn't compete for the UART
puts "Halting processor..."
stop
after 200

# ── Initialize PS UART1 hardware ───────────────────────────────────────────
# The firmware (main.c) switches the u-blox GPS from 9600 (factory default)
# to 115200 baud and saves to flash.  After the first boot the GPS will
# always be at 115200.  We default to 115200 and auto-detect below.
#
# From xparameters.h:  UART1 ref clock = 99999001 Hz (≈100 MHz)
# 115200: baud = 99999001 / (124 * 7) ≈ 115206   (CD=124, BDIV=6)
#   9600: baud = 99999001 / (651 * 16) ≈ 9601     (CD=651, BDIV=15)

proc uart_init_baud {baud} {
    global UART_CR UART_MR UART_IDR UART_BRGR UART_BDIV UART_RXTOUT

    # Disable all UART1 interrupts
    mwr $UART_IDR 0xFFFFFFFF

    # Reset TX and RX logic (bits 1:0 = TXRST | RXRST)
    mwr $UART_CR 0x00000003
    after 10

    # Mode: 8 data bits (CHRL=00), no parity (PAR=100→0x20), 1 stop bit, normal
    mwr $UART_MR 0x00000020

    if {$baud == 115200} {
        mwr $UART_BRGR 124
        mwr $UART_BDIV 6
    } else {
        mwr $UART_BRGR 651
        mwr $UART_BDIV 15
    }

    # RX timeout: 10 character times
    mwr $UART_RXTOUT 10

    # Enable TX and RX (TX_EN=bit4, RX_EN=bit2)
    mwr $UART_CR 0x00000014
    after 100
}

# Helper: check if a byte list looks like valid GPS data (NMEA ASCII or UBX binary)
proc bytes_look_valid {bytes} {
    set total [llength $bytes]
    if {$total == 0} { return 0 }

    # Check for UBX sync bytes (B5 62) — if found, baud rate is correct
    for {set i 0} {$i < $total - 1} {incr i} {
        if {[lindex $bytes $i] == 0xB5 && [lindex $bytes [expr {$i+1}]] == 0x62} {
            return 1
        }
    }

    # Check for NMEA ASCII ($ sign and mostly printable)
    set printable 0
    foreach b $bytes {
        if {($b >= 0x20 && $b < 0x7F) || $b == 0x0D || $b == 0x0A} {
            incr printable
        }
    }
    return [expr {($printable * 100 / $total) > 70}]
}

puts ""
puts "── Initializing PS UART1 ──"

# Read current state for diagnostics
set cr_before  [lindex [mrd -value $UART_CR 1] 0]
set mr_before  [lindex [mrd -value $UART_MR 1] 0]
set brgr_before [lindex [mrd -value $UART_BRGR 1] 0]
set bdiv_before [lindex [mrd -value $UART_BDIV 1] 0]
puts "  Before: CR=0x[format %08X $cr_before] MR=0x[format %08X $mr_before] BRGR=$brgr_before BDIV=$bdiv_before"

# Try 115200 first (firmware saves this to GPS flash)
set gps_baud 115200
uart_init_baud $gps_baud
puts "  Trying $gps_baud baud..."

# Verify
set cr_after  [lindex [mrd -value $UART_CR 1] 0]
set mr_after  [lindex [mrd -value $UART_MR 1] 0]
set brgr_after [lindex [mrd -value $UART_BRGR 1] 0]
set bdiv_after [lindex [mrd -value $UART_BDIV 1] 0]
set sr_after  [lindex [mrd -value $UART_SR 1] 0]
puts "  After:  CR=0x[format %08X $cr_after] MR=0x[format %08X $mr_after] BRGR=$brgr_after BDIV=$bdiv_after"
puts "  Status: 0x[format %08X $sr_after]"

# Wait for GPS data to start filling the RX FIFO
puts "  Waiting 2s for GPS data..."
after 2000
set sr_check [lindex [mrd -value $UART_SR 1] 0]
if {($sr_check & 0x02) == 0} {
    puts "  GPS data detected in RX FIFO!"
} else {
    puts "  WARNING: RX FIFO still empty — GPS may not be on PS UART1 pins"
}

# ── Low-level UART helpers ──────────────────────────────────────────────────

proc uart_status {} {
    global UART_SR
    return [lindex [mrd -value $UART_SR 1] 0]
}

proc uart_rx_empty {} {
    global SR_RXEMPTY
    return [expr {([uart_status] & $SR_RXEMPTY) != 0}]
}

proc uart_tx_full {} {
    global SR_TXFULL
    return [expr {([uart_status] & $SR_TXFULL) != 0}]
}

proc uart_send_byte {b} {
    global UART_FIFO
    # Wait for TX FIFO not full (should be instant)
    for {set i 0} {$i < 100} {incr i} {
        if {![uart_tx_full]} break
        after 1
    }
    mwr $UART_FIFO [expr {$b & 0xFF}]
}

# Fast TX: blast a list of bytes into the TX FIFO with no per-byte status
# checks.  The Zynq TX FIFO is 64 bytes, so frames <=64 bytes fit in one
# shot.  This minimizes inter-byte gaps caused by JTAG round-trips, which
# helps the u-blox frame parser accept the message.
proc uart_send_fast {bytes} {
    global UART_FIFO SR_TXFULL
    # Wait for TX FIFO to be empty first
    for {set i 0} {$i < 200} {incr i} {
        set sr [uart_status]
        if {($sr & 0x08) != 0} break  ;# TXEMPTY
        after 1
    }
    foreach b $bytes {
        mwr $UART_FIFO [expr {$b & 0xFF}]
    }
}

# Send a raw ASCII string (for NMEA commands)
proc uart_send_string {str} {
    global UART_FIFO
    for {set i 0} {$i < 200} {incr i} {
        set sr [uart_status]
        if {($sr & 0x08) != 0} break
        after 1
    }
    for {set i 0} {$i < [string length $str]} {incr i} {
        set ch [scan [string index $str $i] %c]
        mwr $UART_FIFO $ch
    }
}

# Read N bytes from RX FIFO into a list (for diagnostics)
proc uart_read_n {n {timeout_ms 2000}} {
    set bytes {}
    set deadline [expr {[clock milliseconds] + $timeout_ms}]
    while {[llength $bytes] < $n && [clock milliseconds] < $deadline} {
        set b [uart_recv_byte [expr {$deadline - [clock milliseconds]}]]
        if {$b == -1} {
            after 10
            continue
        }
        lappend bytes $b
    }
    return $bytes
}

proc uart_recv_byte {{timeout_ms 500}} {
    global UART_FIFO
    set deadline [expr {[clock milliseconds] + $timeout_ms}]
    while {[uart_rx_empty]} {
        if {[clock milliseconds] > $deadline} { return -1 }
        after 1
    }
    set val [lindex [mrd -value $UART_FIFO 1] 0]
    return [expr {$val & 0xFF}]
}

# Drain all bytes from RX FIFO (discard NMEA garbage)
proc uart_flush {} {
    set count 0
    while {![uart_rx_empty]} {
        uart_recv_byte 10
        incr count
    }
    return $count
}

# ── UBX protocol ────────────────────────────────────────────────────────────

proc ubx_checksum {bytes} {
    set ck_a 0
    set ck_b 0
    foreach b $bytes {
        set ck_a [expr {($ck_a + $b) & 0xFF}]
        set ck_b [expr {($ck_b + $ck_a) & 0xFF}]
    }
    return [list $ck_a $ck_b]
}

proc ubx_send_poll {cls id {payload {}}} {
    set len [llength $payload]
    set len_lo [expr {$len & 0xFF}]
    set len_hi [expr {($len >> 8) & 0xFF}]

    set body [list $cls $id $len_lo $len_hi]
    set body [concat $body $payload]
    set ck [ubx_checksum $body]

    # Build complete frame and blast it in one fast burst
    set frame [concat [list 0xB5 0x62] $body $ck]
    uart_send_fast $frame
}

# Read bytes from UART into a list, draining FIFO multiple times
# to handle the slow JTAG vs continuous NMEA stream
proc uart_read_burst {total_timeout_ms} {
    set bytes {}
    set deadline [expr {[clock milliseconds] + $total_timeout_ms}]

    while {[clock milliseconds] < $deadline} {
        set b [uart_recv_byte [expr {$deadline - [clock milliseconds]}]]
        if {$b == -1} {
            # FIFO empty — bytes arrive at ~1ms each at 9600 baud.
            # JTAG reads can outpace UART, so wait generously before
            # concluding the response is complete.
            set empty_streak 0
            while {[uart_rx_empty] && $empty_streak < 10 && [clock milliseconds] < $deadline} {
                after 50
                incr empty_streak
            }
            if {[uart_rx_empty]} break
            continue
        }
        lappend bytes $b
    }
    return $bytes
}

# Search a byte list for a UBX frame with matching class/id
proc find_ubx_frame {bytes expected_cls expected_id} {
    set n [llength $bytes]
    for {set i 0} {$i < $n - 7} {incr i} {
        if {[lindex $bytes $i] != 0xB5} continue
        if {[lindex $bytes [expr {$i+1}]] != 0x62} continue

        set cls [lindex $bytes [expr {$i+2}]]
        set mid [lindex $bytes [expr {$i+3}]]

        if {$cls != $expected_cls || $mid != $expected_id} continue

        set len_lo [lindex $bytes [expr {$i+4}]]
        set len_hi [lindex $bytes [expr {$i+5}]]
        set payload_len [expr {$len_lo + ($len_hi << 8)}]
        set frame_len [expr {6 + $payload_len + 2}]

        if {$i + $frame_len > $n} continue  ;# incomplete

        # Extract full frame
        set frame [lrange $bytes $i [expr {$i + $frame_len - 1}]]

        # Verify checksum
        set body [lrange $frame 2 [expr {5 + $payload_len}]]
        set ck [ubx_checksum $body]
        set ck_a [lindex $frame end-1]
        set ck_b [lindex $frame end]
        if {[lindex $ck 0] == $ck_a && [lindex $ck 1] == $ck_b} {
            return $frame
        }
    }
    return {}
}

proc bytes_to_hex {bytes} {
    set hex ""
    foreach b $bytes {
        append hex [format "%02X " $b]
    }
    return [string trimright $hex]
}

proc bytes_to_hex_compact {bytes} {
    set hex ""
    foreach b $bytes {
        append hex [format "%02X" $b]
    }
    return $hex
}

# ── Poll one UBX config register (with retries) ────────────────────────────

proc ubx_poll_register {name cls id {payload {}}} {
    puts ""
    puts ">>> Polling $name"

    # Build TX frame for display
    set len [llength $payload]
    set len_lo [expr {$len & 0xFF}]
    set len_hi [expr {($len >> 8) & 0xFF}]
    set body [list $cls $id $len_lo $len_hi]
    set body [concat $body $payload]
    set ck [ubx_checksum $body]
    set tx_frame [concat [list 0xB5 0x62] $body $ck]
    puts "    TX: [bytes_to_hex $tx_frame]"

    for {set attempt 1} {$attempt <= 3} {incr attempt} {
        if {$attempt > 1} {
            puts "    Retry $attempt/3..."
        }

        # Flush any buffered NMEA
        set flushed [uart_flush]
        after 200
        uart_flush

        # Send poll request
        ubx_send_poll $cls $id $payload

        # Start reading immediately to prevent FIFO overflow.
        # At 9600 baud, the 64-byte RX FIFO fills in ~67ms.
        # Large responses (CFG-GNSS = 68 bytes) overflow if we
        # don't start draining before transmission completes.
        after 20
        set raw [uart_read_burst 5000]

        if {[llength $raw] == 0} {
            puts "    (no data received)"
            continue
        }

        puts "    Read [llength $raw] raw bytes"

        # Search for the expected UBX response
        set frame [find_ubx_frame $raw $cls $id]

        if {[llength $frame] > 0} {
            set payload_len [expr {[lindex $frame 4] + ([lindex $frame 5] << 8)}]
            puts "    RX ([llength $frame] bytes, payload $payload_len):"
            puts "    [bytes_to_hex $frame]"
            return $frame
        }

        puts "    UBX response not found in stream, retrying..."
    }

    puts "    ** FAILED after 3 attempts **"
    return {}
}

# ── Register definitions ────────────────────────────────────────────────────

set registers {
    {"CFG-PRT   (Port Settings)"      0x06 0x00 {0x01}}
    {"CFG-RATE  (Measurement Rate)"    0x06 0x08 {}}
    {"CFG-ANT   (Antenna / Pin 10)"    0x06 0x13 {}}
    {"CFG-NAV5  (Navigation Engine)"   0x06 0x24 {}}
    {"CFG-TP5   (Timepulse / 1PPS)"    0x06 0x31 {0x00}}
    {"CFG-ITFM  (Jamming Mitigation)"  0x06 0x39 {}}
    {"CFG-GNSS  (GNSS Configuration)"  0x06 0x3E {}}
    {"MON-VER   (SW/HW Version)"       0x0A 0x04 {}}
    {"MON-HW    (HW Status/Antenna)"   0x0A 0x09 {}}
    {"NAV-SAT   (Satellite Info)"      0x01 0x35 {}}
}

# ── Main ────────────────────────────────────────────────────────────────────

puts ""
puts "========================================================================"
puts "  u-blox NEO-M8N  —  Golden Configuration Dump (XSCT/JTAG)"
puts "========================================================================"
puts ""
puts "Note: JTAG register access is slower than native UART."
puts "      Each register poll may take 5-10 seconds. Be patient."
puts ""

# Quick sanity check — read UART status register
set sr [uart_status]
puts "UART1 status register = 0x[format %08X $sr]"
if {$sr == 0 || $sr == 0xFFFFFFFF} {
    puts "WARNING: UART1 may not be initialized! Status looks invalid."
    puts "         Make sure firmware has run at least once to configure UART1."
}

# Flush initial NMEA buffer
puts "Flushing NMEA buffer..."
set flushed [uart_flush]
after 500
set flushed2 [uart_flush]
puts "Flushed [expr {$flushed + $flushed2}] bytes"

# ── Diagnostic: dump raw bytes to verify baud rate ─────────────────────────
puts ""
puts "Reading 100 bytes for diagnostic..."
after 500
set diag [uart_read_n 100 3000]
puts "  Got [llength $diag] bytes"
if {[llength $diag] > 0} {
    # Hex dump
    set hex ""
    foreach b $diag { append hex [format "%02X " $b] }
    puts "  HEX: [string trimright $hex]"
    # ASCII dump (replace non-printable with '.')
    set ascii ""
    foreach b $diag {
        if {$b >= 0x20 && $b < 0x7F} {
            append ascii [format %c $b]
        } else {
            append ascii "."
        }
    }
    puts "  ASCII: $ascii"

    # Auto-detect: if data isn't valid ASCII, baud rate is wrong — try the other one
    if {![bytes_look_valid $diag]} {
        if {$gps_baud == 115200} {
            set alt_baud 9600
        } else {
            set alt_baud 115200
        }
        puts ""
        puts "  Data is garbled at $gps_baud — switching to $alt_baud baud..."
        set gps_baud $alt_baud
        uart_init_baud $gps_baud
        after 1500
        uart_flush
        after 500
        set diag2 [uart_read_n 100 3000]
        puts "  Got [llength $diag2] bytes at $gps_baud"
        if {[llength $diag2] > 0} {
            set hex2 ""
            foreach b $diag2 { append hex2 [format "%02X " $b] }
            puts "  HEX: [string trimright $hex2]"
            set ascii2 ""
            foreach b $diag2 {
                if {$b >= 0x20 && $b < 0x7F} {
                    append ascii2 [format %c $b]
                } else {
                    append ascii2 "."
                }
            }
            puts "  ASCII: $ascii2"
            if {[bytes_look_valid $diag2]} {
                puts "  Valid ASCII at $gps_baud — using this baud rate."
            } else {
                puts "  WARNING: Data still garbled at $gps_baud. Check wiring/clock."
            }
        }
    } else {
        puts "  Valid GPS data detected at $gps_baud baud."
    }
}

# ── Silence NMEA output ────────────────────────────────────────────────────
# Try multiple approaches to stop NMEA flooding the 64-byte FIFO.
# Baud rate in payloads must match the GPS's current baud rate.

puts ""
puts "Silencing NMEA output (GPS at $gps_baud baud)..."

# Build baud-rate-dependent payloads
if {$gps_baud == 115200} {
    # baudRate bytes: 115200 = 0x0001C200 → little-endian 00 C2 01 00
    set baud_bytes_le {0x00 0xC2 0x01 0x00}
    set pubx_silence "\$PUBX,41,1,0007,0001,115200,0*1A\r\n"
    set pubx_restore "\$PUBX,41,1,0007,0003,115200,0*18\r\n"
} else {
    # baudRate bytes: 9600 = 0x00002580 → little-endian 80 25 00 00
    set baud_bytes_le {0x80 0x25 0x00 0x00}
    set pubx_silence "\$PUBX,41,1,0007,0001,9600,0*12\r\n"
    set pubx_restore "\$PUBX,41,1,0007,0003,9600,0*10\r\n"
}

# Approach 1: UBX CFG-MSG — disable NAV-PVT periodic output on UART1
# The firmware enables NAV-PVT (01 07) at 1Hz. Disable it: rate=0 on UART1.
# CFG-MSG payload: class=0x01, id=0x07, rate[6] = {0,0,0,0,0,0} (all ports off)
puts "  Attempt 1: UBX CFG-MSG (disable NAV-PVT)..."
uart_flush
ubx_send_poll 0x06 0x01 {0x01 0x07 0x00 0x00 0x00 0x00 0x00 0x00}
after 1500
uart_flush
after 1000
if {[uart_rx_empty]} {
    puts "  Periodic output silenced via CFG-MSG (NAV-PVT off)"
} else {
    set leftover [uart_flush]
    puts "  CFG-MSG: still $leftover bytes arriving"

    # Approach 2: UBX CFG-PRT — set outProtoMask to UBX only (disables NMEA)
    puts "  Attempt 2: UBX CFG-PRT (mode=0x08D0, UBX-only output)..."
    uart_flush
    set prt_d0 [concat {0x01 0x00 0x00 0x00 0xD0 0x08 0x00 0x00} $baud_bytes_le {0x07 0x00 0x01 0x00 0x00 0x00 0x00 0x00}]
    ubx_send_poll 0x06 0x00 $prt_d0
    after 1500
    uart_flush
    after 1000
    if {[uart_rx_empty]} {
        puts "  Periodic output silenced via CFG-PRT (0x08D0)"
    } else {
        set leftover [uart_flush]
        puts "  CFG-PRT 0x08D0: still $leftover bytes arriving"

        # Approach 3: PUBX NMEA command (in case GPS still outputs NMEA)
        puts "  Attempt 3: PUBX NMEA command..."
        uart_flush
        uart_send_string $pubx_silence
        after 1500
        uart_flush
        after 1000
        if {[uart_rx_empty]} {
            puts "  Periodic output silenced via PUBX command"
        } else {
            set leftover [uart_flush]
            puts "  WARNING: Could not silence periodic output ($leftover bytes/s still flowing)"
            puts "  Results may be unreliable for large responses (CFG-GNSS)"
        }
    }
}

# ── Switch GPS to 9600 for polling ─────────────────────────────────────────
# At 115200, the 64-byte RX FIFO overflows for responses > 64 bytes
# (CFG-GNSS = 68 bytes).  JTAG reads are too slow to drain the FIFO
# before it fills.  At 9600, bytes arrive slowly enough for JTAG to keep up.
if {$gps_baud == 115200} {
    puts ""
    puts "Switching GPS to 9600 baud for FIFO-safe polling..."
    # CFG-PRT SET: UART1, mode=0x08C0 (8N1), 9600 baud, in=UBX+NMEA+RTCM, out=UBX
    ubx_send_poll 0x06 0x00 {0x01 0x00 0x00 0x00 0xC0 0x08 0x00 0x00 0x80 0x25 0x00 0x00 0x07 0x00 0x01 0x00 0x00 0x00 0x00 0x00}
    after 200
    uart_init_baud 9600
    after 500
    uart_flush
    set poll_baud 9600
    puts "  Ready to poll at 9600 baud."
} else {
    set poll_baud $gps_baud
}

# ── Stop GNSS engine to silence ALL periodic output ──────────────────────
# At 9600 baud over JTAG, we can't read fast enough to keep up with
# periodic NAV-PVT (100 bytes/s).  GNSS stop halts all navigation output
# while still allowing config register reads.
puts ""
puts "Stopping GNSS engine to silence periodic output..."
uart_flush
ubx_send_poll 0x06 0x04 {0x00 0x00 0x08 0x00}
after 1000
set flushed_a [uart_flush]
after 1000
set flushed_b [uart_flush]
if {[expr {$flushed_a + $flushed_b}] == 0} {
    puts "  GNSS stopped — no periodic output."
} else {
    puts "  WARNING: Still receiving data after GNSS stop ([expr {$flushed_a + $flushed_b}] bytes)."
}

# Poll each register
set results {}
set ok 0
set fail 0

foreach reg $registers {
    set name    [lindex $reg 0]
    set cls     [lindex $reg 1]
    set id      [lindex $reg 2]
    set payload [lindex $reg 3]

    set frame [ubx_poll_register $name $cls $id $payload]
    if {[llength $frame] > 0} {
        lappend results [list $name $frame]
        incr ok
    } else {
        lappend results [list $name {}]
        incr fail
    }
}

# ── Restart GNSS engine ──────────────────────────────────────────────────
puts ""
puts "Restarting GNSS engine..."
ubx_send_poll 0x06 0x04 {0x00 0x00 0x09 0x00}
after 1000
uart_flush

# ── Restore 115200 baud after polling ──────────────────────────────────────
if {$gps_baud == 115200 && $poll_baud == 9600} {
    puts ""
    puts "Restoring GPS to 115200 baud..."
    # CFG-PRT SET: UART1, mode=0x08C0, 115200 baud, in=UBX+NMEA+RTCM, out=UBX
    ubx_send_poll 0x06 0x00 {0x01 0x00 0x00 0x00 0xC0 0x08 0x00 0x00 0x00 0xC2 0x01 0x00 0x07 0x00 0x01 0x00 0x00 0x00 0x00 0x00}
    after 200
    uart_init_baud 115200
    after 500
    uart_flush
}

# ── Summary ─────────────────────────────────────────────────────────────────

puts ""
puts "========================================================================"
puts "  Done.  $ok/[expr {$ok + $fail}] registers read successfully."
if {$fail > 0} {
    puts "  $fail register(s) failed — try reducing NMEA output or retry."
}
puts "========================================================================"

puts ""
puts "-- Copy-paste block (raw UBX frames to inject into reset board) --"
puts ""

foreach entry $results {
    set name  [lindex $entry 0]
    set frame [lindex $entry 1]
    if {[llength $frame] > 0} {
        puts "# $name"
        puts [bytes_to_hex_compact $frame]
        puts ""
    }
}

# ── Decode diagnostic registers ────────────────────────────────────────────

puts ""
puts "========================================================================"
puts "  GPS Diagnostic Decode"
puts "========================================================================"

# Decode MON-VER if we got it
foreach entry $results {
    set name  [lindex $entry 0]
    set frame [lindex $entry 1]
    if {[string match "*MON-VER*" $name] && [llength $frame] > 0} {
        set plen [expr {[lindex $frame 4] + ([lindex $frame 5] << 8)}]
        if {$plen >= 40} {
            set payload [lrange $frame 6 [expr {5 + $plen}]]
            # swVersion: bytes 0-29 (30 bytes, null-terminated ASCII)
            set sw ""
            for {set i 0} {$i < 30} {incr i} {
                set b [lindex $payload $i]
                if {$b == 0} break
                append sw [format %c $b]
            }
            # hwVersion: bytes 30-39 (10 bytes, null-terminated ASCII)
            set hw ""
            for {set i 30} {$i < 40} {incr i} {
                set b [lindex $payload $i]
                if {$b == 0} break
                append hw [format %c $b]
            }
            puts ""
            puts "MON-VER (Firmware Version):"
            puts "  SW version:  $sw"
            puts "  HW version:  $hw"
            # Extension strings: 30 bytes each, starting at offset 40
            set ext_offset 40
            while {$ext_offset + 30 <= $plen} {
                set ext ""
                for {set i $ext_offset} {$i < $ext_offset + 30} {incr i} {
                    set b [lindex $payload $i]
                    if {$b == 0} break
                    append ext [format %c $b]
                }
                if {$ext ne ""} {
                    puts "  Extension:   $ext"
                }
                set ext_offset [expr {$ext_offset + 30}]
            }
        }
    }
}

# Decode MON-HW if we got it
foreach entry $results {
    set name  [lindex $entry 0]
    set frame [lindex $entry 1]
    if {[string match "*MON-HW*" $name] && [llength $frame] > 0} {
        set plen [expr {[lindex $frame 4] + ([lindex $frame 5] << 8)}]
        # MON-HW payload (60 bytes): offset-relative fields
        if {$plen >= 25} {
            set payload [lrange $frame 6 [expr {5 + $plen}]]
            # pinSel(4) pinBank(4) pinDir(4) pinVal(4) noisePerMS(2)
            set noise [expr {[lindex $payload 16] + ([lindex $payload 17] << 8)}]
            # agcCnt(2)
            set agc [expr {[lindex $payload 18] + ([lindex $payload 19] << 8)}]
            # aStatus(1) aPower(1)
            set aStatus [lindex $payload 20]
            set aPower  [lindex $payload 21]
            # flags(1)
            set hwflags [lindex $payload 22]
            # jamInd(1)  — offset 45 in payload
            set jamInd 0
            if {$plen >= 46} {
                set jamInd [lindex $payload 45]
            }

            set astat_names [list "INIT" "DONTKNOW" "OK" "SHORT" "OPEN"]
            set apow_names  [list "OFF" "ON" "DONTKNOW"]
            set astat_str [lindex $astat_names $aStatus]
            if {$astat_str eq ""} { set astat_str "UNKNOWN($aStatus)" }
            set apow_str [lindex $apow_names $aPower]
            if {$apow_str eq ""} { set apow_str "UNKNOWN($aPower)" }

            puts ""
            puts "MON-HW (Hardware Status):"
            puts "  Antenna status:  $astat_str"
            puts "  Antenna power:   $apow_str"
            puts "  Noise level:     $noise counts/ms"
            puts "  AGC monitor:     $agc (8191=max, low=strong signal or jamming)"
            puts "  Jamming ind:     $jamInd (0=none, 255=severe)"
            puts "  HW flags:        0x[format %02X $hwflags] (bit0=rtcCalib, bit1=safeBoot)"
        }
    }
}

# Decode NAV-SAT if we got it
foreach entry $results {
    set name  [lindex $entry 0]
    set frame [lindex $entry 1]
    if {[string match "*NAV-SAT*" $name] && [llength $frame] > 0} {
        set plen [expr {[lindex $frame 4] + ([lindex $frame 5] << 8)}]
        if {$plen >= 8} {
            set payload [lrange $frame 6 [expr {5 + $plen}]]
            # iTOW(4) version(1) numSvs(1) reserved(2)
            set numSvs [lindex $payload 5]
            puts ""
            puts "NAV-SAT (Satellite Visibility):"
            puts "  Satellites visible: $numSvs"
            if {$numSvs == 0} {
                puts "  ** NO SATELLITES VISIBLE — antenna problem confirmed **"
            } else {
                set gnss_ids [list "GPS" "SBAS" "Galileo" "BeiDou" "IMES" "QZSS" "GLONASS"]
                set count 0
                for {set s 0} {$s < $numSvs && ($s * 12 + 8) <= $plen} {incr s} {
                    set off [expr {8 + $s * 12}]
                    set gnssId [lindex $payload $off]
                    set svId   [lindex $payload [expr {$off + 1}]]
                    set cno    [lindex $payload [expr {$off + 2}]]
                    set elev   [lindex $payload [expr {$off + 3}]]
                    if {$elev > 127} { set elev [expr {$elev - 256}] }
                    set flags  [expr {[lindex $payload [expr {$off + 8}]] + ([lindex $payload [expr {$off + 9}]] << 8) + ([lindex $payload [expr {$off + 10}]] << 16) + ([lindex $payload [expr {$off + 11}]] << 24)}]
                    set used [expr {($flags >> 3) & 1}]
                    set healthy [expr {($flags >> 4) & 1}]
                    set gnss_name [lindex $gnss_ids $gnssId]
                    if {$gnss_name eq ""} { set gnss_name "SYS$gnssId" }
                    if {$cno > 0 || $count < 10} {
                        puts [format "  %7s SV%3d  CNR=%2d dBHz  elev=%3d°  used=%d  healthy=%d" $gnss_name $svId $cno $elev $used $healthy]
                        incr count
                    }
                }
                if {$numSvs > $count} {
                    puts "  ... and [expr {$numSvs - $count}] more with CNR=0"
                }
            }
        }
    }
}

# ── Restore periodic output ──────────────────────────────────────────────────
puts "Restoring NAV-PVT periodic output..."
# Re-enable NAV-PVT at 1Hz on UART1 (rate[1]=1 for UART1)
ubx_send_poll 0x06 0x01 {0x01 0x07 0x00 0x01 0x00 0x00 0x00 0x00}
after 200
# Also restore NMEA+UBX output protocol
set prt_restore [concat {0x01 0x00 0x00 0x00 0xD0 0x08 0x00 0x00} $baud_bytes_le {0x07 0x00 0x03 0x00 0x00 0x00 0x00 0x00}]
ubx_send_poll 0x06 0x00 $prt_restore
after 200

# Resume processor
puts "Resuming processor..."
con
puts "Done. Processor resumed."
