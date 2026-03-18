                                                                                                                                                                             
  The GPS receiver chip is working fine — it's communicating, processing, and outputting data normally. But it's receiving zero satellite signals, which means the RF path from the antenna  
  to the chip is broken.
                                                                                                                                                                                             
  This happened after a power cycle. The most likely cause is the U.FL antenna connector came loose — these are micro snap-on connectors known to be unreliable, and vibration or thermal
  cycling from power off/on can dislodge them.

  We need physical access to the board to:
  1. Check/reseat the U.FL antenna connector (2 seconds to fix if that's it)
  2. If that doesn't work, try a different GPS antenna

  No software fix can solve this — we've already ruled out all software causes.