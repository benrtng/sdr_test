Session Summary — GPS Debug (2026-03-05)                                                                                                                                         
                                                                                                                                                                                   
  What we did                                                                                                                                                                      
                  
  1. Fixed XSCT config dump script (ubx_dump_xsct.tcl)                                                                                                                             
  - Changed baud rate from 9600 → 115200 (GPS was already at 115200 from firmware)                                                                                                 
  - Added auto-detect: checks for UBX sync bytes (B5 62), not just ASCII
  - Added 9600 baud switch before polling to prevent FIFO overflow on CFG-GNSS (68 bytes > 64-byte FIFO)
  - Changed NMEA silencing to use CFG-MSG (disable NAV-PVT) instead of PUBX commands
  - Added MON-HW and NAV-SAT diagnostic polls
  - Result: 9/9 registers dumped successfully

  2. Verified golden config matches between machines
  - CFG-PRT: 115200, mode=0x08C0, UBX only
  - CFG-ANT: flags=0x001B (power ON, PIO16) ✅
  - CFG-GNSS: GPS+SBAS+QZSS+GLONASS ✅
  - All registers identical

  3. Fixed firmware GPS cold start issue (src/main.c)
  - Added UPD-SOS restore (cmd=1) — almanac/ephemeris was saved to flash but never loaded back at boot. GPS was doing blind cold start every time.
  - Added MGA-INI-TIME_UTC — sends compile-time date to GPS as approximate time (tAccS=3600s). Turns 12-min blind cold start into ~30-60s aided start.
  - Increased timeout from 120s → 300s

  4. Diagnosed 0-satellite issue
  - Time assist confirmed working (GPS now shows 2026, was showing 2015)
  - MON-HW: antenna status=OK, power=ON, AGC=3900, jamming=27/255
  - NAV-SAT: only 1 satellite visible (SV19, CNR=0 dBHz)
  - 300 seconds in clean RF (no RFSoC) with time assist = still 0 satellites
  - Conclusion: hardware fault — likely dead antenna LNA or loose U.FL connector

  Next steps

  1. Reseat the U.FL antenna connector (press firmly until it clicks)
  2. Try a different GPS antenna if available
  3. If neither works → GPS module RF front-end may be damaged

  Files modified

  - /home/sdr/ws_anno/sdr_test/ubx_dump_xsct.tcl — baud rate fix, auto-detect, FIFO overflow fix, diagnostics
  - /home/sdr/ws_anno/sdr_test/src/main.c — UPD-SOS restore, MGA-INI time assist, 300s timeout