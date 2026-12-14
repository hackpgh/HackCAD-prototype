---
id: FL-CAM-01
title: Can this job be posted?
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-5]
realizes: [UC-CAM-05]
hash: 655a9899f9d5
pins: [definition@0.3.0, design@0.4.8]
---

N1: start "Post G-code clicked" [DLG-CAM-03] → N2
N2: decision "Simulated since the last change?" → N3 "yes" | N10 "no"
N3: decision "Any finding left?" → N10 "yes" | N4 "no"
N4: decision "Machine profile ready?" → N5 "yes" | N10 "no"
N5: decision "Bits, feeds and speeds within limits?" → N6 "yes" | N10 "no"
N6: decision "Member's dry run confirmed on this machine?" → N8 "yes" | N7 "no"
N7: action "Dry run switched on; turning it off asks first" [DLG-CAM-03] → N8
N8: gate "Files written and read back without a difference" → N9 "same" | N10 "different"
N9: end "Files saved, setup sheet offered"
N10: end "No file written; every reason listed"
