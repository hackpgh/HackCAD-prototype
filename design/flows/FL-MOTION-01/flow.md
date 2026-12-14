---
id: FL-MOTION-01
title: Finding a gear pair that fits
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
serves: [F-MOT-1]
realizes: [UC-MOTION-01]
hash: 7ad3d23ec7d1
pins: [definition@0.2.0]
---

N1: start "Ratio and tooth size set" [DLG-MOTION-01] → N2
N2: decision "Is the distance between shafts fixed?" → N4 "yes" | N3 "no"
N3: action "Use a pinion of 20 teeth or more that gives whole teeth" → N6
N4: decision "Do whole teeth fit the distance at this ratio?" → N6 "yes" | N5 "no"
N5: action "Offer the two nearest ratios and any tooth size that fits" → N2
N6: decision "Both gears at least 12 teeth?" → N7 "yes" | N8 "no"
N7: end "Show both gears meshing"
N8: action "Say the minimum and offer a smaller tooth size" → N2
