---
id: FL-LIB-05
title: Use a router base or measure a plate
status: active
version: 0.16.7
rev: 0
maturity: draft
area: LIB
serves: [F-LIB-1]
realizes: [UC-LIB-05]
hash: cbd855e50426
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member opens the Hardware shelf ▸ Router bases" [SCR-LIB-01] → N2
N2: action "The member picks the model; its hole pattern and plate size are shown…" [SCR-LIB-01] → N3
N3: decision "the model is not listed?" → N6 "yes" | N4 "no"
N4: action "The member uses the pattern in the Hole tool or inserts the plate as a…" → N5
N5: end "The holes match the base; a measured plate is kept in My library"
N6: end "'Measure from my plate' opens DLG-LIB-03"
