---
id: FL-ASM-04
title: Print the bill of materials
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ASM
serves: [F-ASM-3]
realizes: [UC-ASM-04]
hash: 0d2cc807e322
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member clicks Print BOM" [SCR-ASM-03] → N2
N2: action "The list opens grouped by process with quantities and lengths (SCR-ASM-03)" [SCR-ASM-03] → N3
N3: decision "a part has no process?" → N8 "yes" | N4 "no"
N4: decision "the member wants to find these parts in the model?" → N9 "yes" | N5 "no"
N5: action "The member checks the cut list and clicks Print" → N6
N6: decision "the list is longer than a page?" → N10 "yes" | N7 "no"
N7: end "A printed page or PDF; the project is not changed"
N8: end "it is listed first under Not decided, with a chip to set it"
N9: end "Show in tree filters the tree to the group's process (SCR-ASM-01)"
N10: end "it continues with the group heading repeated, and the page count is shown"
