---
id: FL-ELEC-10
title: Build the board at the bench
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ELEC
serves: [F-ELEC-8]
realizes: [UC-ELEC-10]
hash: 3b1cbb5f16eb
pins: [definition@0.11.1]
---

N1: start "The member clicks Build sheet" [SCR-ELEC-08] → N2
N2: action "The member checks the top view and the mirrored underside in SCR-ELEC-08" [SCR-ELEC-08] → N3
N3: decision "connections are still open?" → N9 "yes" | N4 "no"
N4: action "The member checks that the listed jumper lengths are in stock" → N5
N5: action "The member clicks Print at 1:1, and measures the 50 mm line on the paper" → N6
N6: decision "the line is not 50 mm?" → N10 "yes" | N7 "no"
N7: action "The member lays the board on the paper and solders in the printed order: J1…" → N8
N8: end "A soldered board"
N9: end "the sheet says how many"
N10: end "the printer scaled the page; the member prints again at 100%"
