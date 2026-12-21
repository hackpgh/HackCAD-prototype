---
id: FL-CAM-05
title: Mill a circuit board
status: active
version: 0.16.7
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-8, F-CAM-6 (S3)]
realizes: [UC-CAM-03]
hash: f9afc5e8623e
pins: [definition@0.11.1]
---

N1: start "The member clicks Mill this board on the board, or Import copper layers in…" [SCR-CAM-05] → N2
N2: action "CAM opens with the space's desktop CNC and copper-clad stock chosen…" [SCR-CAM-05] → N3
N3: decision "an imported layer has an open outline?" → N12 "yes" | N4 "no"
N4: action "The member reviews the operations: isolation, one drill pass per hole size…" → N5
N5: decision "a gap is narrower than the bit's cut?" → N13 "yes" | N6 "no"
N6: decision "two nets touch?" → N14 "yes" | N7 "no"
N7: action "The member turns on Height map and probes or touches off the grid points…" [DLG-CAM-06] → N8
N8: decision "the machine has no probe?" → N15 "yes" | N9 "no"
N9: action "The member simulates each side (SCR-CAM-03) and posts (DLG-CAM-03)" [SCR-CAM-03] → N10
N10: decision "the machine profile is not complete?" → N16 "yes" | N11 "no"
N11: end "A job linked to the board is stored, with one file per side on a machine that…"
N12: end "the layer is named and the gap is marked"
N13: end "it is marked on the board, with Use a finer bit and Go to the board"
N14: end "the job says which, and it cannot be posted until the board is fixed"
N15: end "the manual Z-touch steps are shown instead"
N16: end "posting lists what is missing and opens the machine setup"
