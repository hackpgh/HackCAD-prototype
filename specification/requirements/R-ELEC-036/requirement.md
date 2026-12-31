---
id: R-ELEC-036
title: Battery pocket and checklist
status: active
version: pending
rev: 2
page: REQ.ELEC
slot: reqs
order: 36
source: [F-ELEC-7.C2, F-ELEC-7.AC2, SRC-15#p28, SRC-19#p21]
requires: [R-ELEC-035]
constrained_by: [A-LIB-1, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-09.E3, SCR-ELEC-09.S3, SCR-ELEC-09.I3]
hash: 098a1f4c6865
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-LIB-1]
---

C1: A-LIB-1 MUST provide a battery whose sizes can be typed and that builds its own pocket in the part it is placed on: ribs 4 mm high and two strap slots, with 1 mm of clearance to the battery on each side.
C2: A-ELEC-1 MUST report the smallest distance from the battery to the board and its parts, as an error below 0 and a warning below 1 mm.
C3: A-ELEC-1 MUST report as a warning each edge sharper than 90° (inner angle) and each screw or insert whose point lies within 5 mm of the battery, with its name, and as a warning each part near the battery that could not be searched for edges.
C4: A-ELEC-1 MUST keep three points to confirm for every battery: protected cell, fuse fitted, no sharp edges near the pocket.
C5: A-ELEC-1 MUST report a warning with the number of points confirmed until all three are, and clear them when the battery part is exchanged.
V1: A new battery reads "Battery: 0 of 3 points confirmed" and that row is OK only after all three are ticked.
