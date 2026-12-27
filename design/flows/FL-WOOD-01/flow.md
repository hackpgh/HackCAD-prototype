---
id: FL-WOOD-01
title: Join, test, fix
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-3, F-WOOD-8]
realizes: [UC-WOOD-01]
hash: c18607b41e57
pins: [definition@0.12.3, design@0.17.3]
---

N1: start "Select two parts that meet" [SCR-WOOD-03] → N2
N2: decision "Does the joint suit them?" → N3 "yes" | N1 "no, pick others"
N3: action "Choose the joint and its sizes" → N4
N4: action "Both parts change" → N5
N5: decision "Does Test fit find a gap or overlap?" [SCR-WOOD-04] → N6 "yes" | N8 "no"
N6: decision "How to repair it?" → N5 "Fix fit" | N7 "Edit the part"
N7: action "Change the part's size" → N5
N8: end "All joints fit"
