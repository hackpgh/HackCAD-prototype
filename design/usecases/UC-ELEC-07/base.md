---
id: UC-ELEC-07
title: Mount modules and boards that are not in the library
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-27#p19, SRC-24#p20, SRC-23#p13, SRC-19#p16]
persona: all
serves: [F-ELEC-9, F-ELEC-7]
realizes: [F-ELEC-9.UC-1, F-ELEC-9.UC-2, F-ELEC-9.UC-3, F-ELEC-7.UC-3]
satisfies: [F-ELEC-9.AC1, F-ELEC-9.AC2, F-ELEC-9.AC3, F-ELEC-9.AC4, F-ELEC-9.AC5, F-ELEC-7.AC5, F-ELEC-7.AC6, F-ELEC-7.AC7]
screens: [DLG-ELEC-06, DLG-ELEC-07, DLG-ELEC-08, SCR-ELEC-09]
maturity: draft
hash: de7cd21506e3
pins: [definition@0.3.0, design@0.4.8]
---

G1: Hold ready-made boards in place without measuring hole patterns by hand.
P1: A project with the Electronics tools.
T1: The member drags modules from the Electronics shelf into the view.
S1: The member clicks Mounting plate; DLG-ELEC-06 shows a plate with a standoff under every hole.
S2: The member checks that modules which were too close have moved apart to 2 mm.
S3: The member clicks OK; the plate appears with the print chip.
X1: T1 — there is one module and a body to hold it → the member drops it on the body's floor and chooses Part + standoffs; Design check reports the clearance.
X2: T1 — the board is not in the library → the member chooses Reference board in DLG-ELEC-07 and types its size, holes and ports.
X3: X2 — the member has no callipers → Board from photo traces a photo over a ruler; the member then types the true size.
X4: T1 — the display is not in the library → Measure my display in DLG-ELEC-08 asks for seven readings.
O1: The boards are in the project with their real holes and ports, ready for a case.
<!-- file: prose.md -->
Modules are parts with real mounting holes, so the plate needs no measuring. For anything else, a few measurements or a photo are enough to stand in for the real board.
