---
id: FL-CAM-02
title: Machine setup and air cut
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-6]
realizes: [UC-CAM-04]
hash: 5d6a89dbab7c
pins: [definition@0.3.0, design@0.4.8]
---

N1: start "New machine or Finish setup" [DLG-CAM-04] → N2
N2: action "Enter travel, feeds, spindle and units" → N3
N3: action "Choose bit change, Z measurement and probe" → N4
N4: action "Save and run the air-cut test" → N5
N5: decision "What did the machine do?" → N6 "as drawn" | N7 "an axis reversed" | N8 "size off by 5% or less" | N9 "size off by more than 5%"
N6: decision "Bit-change commands known?" → N10 "yes" | N11 "no"
N7: action "Flip that axis" → N4
N8: action "Correct that axis's scale" → N4
N9: action "Check the units" → N2
N10: end "Ready: can be used and shared"
N11: end "Saved as Not ready: cannot post"
