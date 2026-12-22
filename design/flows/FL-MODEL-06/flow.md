---
id: FL-MODEL-06
title: Round and bevel edges
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-FEAT-3]
realizes: [UC-MODEL-06]
hash: e7896c35cbba
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member presses F (Fillet) or C (Chamfer)" [SCR-MODEL-06] → N2
N2: action "The member clicks an edge; the whole smooth chain is picked as group A…" [SCR-MODEL-06] → N3
N3: decision "all inside corners are wanted?" → N12 "yes" | N4 "no"
N4: decision "only one edge of a chain is wanted?" → N13 "yes" | N5 "no"
N5: action "The member types the radius, or =name" → N6
N6: decision "the radius is too large?" → N14 "yes" | N7 "no"
N7: action "The member clicks Add group and picks more edges as group B" → N8
N8: decision "B must equal A?" → N15 "yes" | N9 "no"
N9: action "The member presses Enter; one step appears in the history" → N10
N10: decision "three rounds meet in a pinched corner?" → N16 "yes" | N11 "no"
N11: end "One step holds all groups; each value can be edited or named later"
N12: end "the member clicks 'Inside corners'"
N13: end "the member switches 'Tangent chain' off"
N14: end "red ghost and 'Too large for this edge · Try 1.5 mm'"
N15: end "the member sets 'Same as A'"
N16: end "the member sets Corners to 'Smooth blend' first"
