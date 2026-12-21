---
id: FL-ELEC-07
title: Mount modules and boards that are not in the library
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ELEC
serves: [F-ELEC-9, F-ELEC-7]
realizes: [UC-ELEC-07]
hash: 23c79d6a9439
pins: [definition@0.11.1]
---

N1: start "The member drags modules from the Electronics shelf into the view" [DLG-ELEC-06] → N2
N2: action "The member clicks Mounting plate; DLG-ELEC-06 shows a plate with a standoff…" [DLG-ELEC-06] → N3
N3: action "The member checks that modules which were too close have moved apart to 2 mm" → N4
N4: action "The member clicks OK; the plate appears with the print chip" → N5
N5: end "The boards are in the project with their real holes and ports, ready for a…"
