---
id: FL-PRINT-01
title: From bodies to plates
status: active
version: 0.1.0
rev: 0
maturity: draft
area: PRINT
serves: [F-PRT-3]
realizes: [UC-PRINT-01]
hash: 44d10f68fa53
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "Open the Print tab" [SCR-PRINT-01] → N2
N2: decision "Does every body fit the bed?" → N4 "yes" | N3 "no"
N3: action "Split for printing, or turn the body" → N2
N4: action "Give bodies and faces a filament" → N5
N5: action "Compare orientations" [SCR-PRINT-02] → N6
N6: decision "Red overhangs left?" → N5 "try another side" | N7 "none, or accept supports"
N7: action "Pack" → N8
N8: decision "Did the model change?" → N7 "yes, pack again" | N9 "no"
N9: end "Export 3MF"
