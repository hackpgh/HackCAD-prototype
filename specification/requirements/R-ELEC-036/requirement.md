---
id: R-ELEC-036
title: Battery pocket and checklist
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 36
source: [F-ELEC-7.C2, F-ELEC-7.AC2, SRC-15#p28, SRC-19#p21]
requires: [R-ELEC-035]
constrained_by: [A-EVAL-1, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-09.E3, SCR-ELEC-09.S3, SCR-ELEC-09.I3]
hash: 9f24e27fd57b
pins: [specification@0.10.15]
---

C1: A-EVAL-1 MUST build a pocket for a battery reference on a floor with ribs 4 mm high and two strap slots, with 1 mm of clearance to the battery on each side to start.
C2: A-ELEC-1 MUST report the smallest distance from the pocket to the board and its parts, as an error below 0 and a warning below 1 mm.
C3: A-ELEC-1 MUST report as a warning each edge sharper than 90° (inner angle) and each screw or insert whose point lies within 5 mm of the battery, with its name.
C4: A-ELEC-1 MUST keep three points to confirm for every battery: protected cell, fuse fitted, no sharp edges near the pocket.
C5: A-ELEC-1 MUST report a warning with the number of points confirmed until all three are, and clear them when the battery part is exchanged.
V1: A new 4000 mAh pocket reads "Battery: 0 of 3 points confirmed" and passes only after all three are ticked.
