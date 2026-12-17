---
id: R-ELEC-026
title: Enclosure from a board
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 26
source: [F-ELEC-5.C1, F-ELEC-5.C2, F-ELEC-5.AC1, F-ELEC-5.AC2, SRC-16#p23, SRC-23#p13, SRC-27#p21]
requires: [R-ELEC-011, R-ELEC-024, R-ELEC-025]
constrained_by: [A-EVAL-1, A-ELEC-1, A-PROF-1, A-UI-1]
design: [DLG-ELEC-03.E1, DLG-ELEC-03.E2, DLG-ELEC-03.E3, DLG-ELEC-03.E4, DLG-ELEC-03.E5, DLG-ELEC-03.E6, DLG-ELEC-03.E10, DLG-ELEC-03.S1, DLG-ELEC-03.S2, DLG-ELEC-03.S3, DLG-ELEC-03.I1, DLG-ELEC-03.I2, DLG-ELEC-03.I3]
hash: 42305364a7e5
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST build from any board or mounting plate one Enclosure feature with two closed bodies, a base and a lid, both with the process print.
C2: A-EVAL-1 MUST make the inside of the walls the board's outline plus the clearance on each side, and the outside that plus the wall, with the board's corner radius grown by the same amounts.
C3: A-EVAL-1 MUST start with a wall of 2 mm and a clearance of 1 mm for a board or 0 mm for a mounting plate.
C4: A-EVAL-1 MUST make the inside height the standoff height, the board thickness, the tallest part above the board and 2 mm of room added together, with a standoff height of 5 mm or more when parts below need it.
C5: A-EVAL-1 MUST stand a standoff under each mounting hole for the chosen fixing, or four corner supports when the board has no holes.
C6: A-EVAL-1 MUST close the lid with a snap fit or with screws at the corners, using the clearance of the project's printer profile.
C7: A-EVAL-1 MUST add for a fan of 30 or 40 mm a round grille and four screw holes 24 or 32 mm apart in the lid.
C8: A-EVAL-1 MUST refuse a wall thinner than the printer profile's smallest wall with that value.
C9: A-EVAL-1 MUST rebuild the enclosure when the board changes.
C10: A-UI-1 MUST show both bodies as a preview with the lid lifted, with all values filled in before anything is typed.
V1: A 100 × 70 mm board gives a base of 106 × 76 mm outside, and a 74 × 66 mm plate one of 78 × 70 mm.
