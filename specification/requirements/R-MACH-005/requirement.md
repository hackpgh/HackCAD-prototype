---
id: R-MACH-005
title: Clearance holes, counterbores and countersinks
status: active
version: pending
rev: 1
page: REQ.MACH
slot: reqs
order: 5
source: [F-MACH-3.C2, F-MACH-3.AC2, F-MACH-3.AC3]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1]
design: [SCR-MACH-03.E1, SCR-MACH-03.E5, SCR-MACH-03.E6, SCR-MACH-03.S2, UXR-MACH-001]
requires: [R-MACH-004]
hash: 79d0def6b4fb
pins: [specification@0.21.3]
refs: [A-EVAL-1, A-LIB-1, A-UI-1, R-MACH-004]
---

C1: A-LIB-1 MUST hold for each metric size of R-MACH-004 the clearance holes Close, Normal and Loose of ISO 273 (fine, medium and coarse), and for each inch size those of ASME B18.2.8.
C2: A-LIB-1 MUST hold for each size the head diameter and height of its socket head screw, its counterbore diameter, and the head diameter of its flat head screw.
C3: A-EVAL-1 MUST make a counterbore with the table's diameter and as deep as the head is high.
C4: A-EVAL-1 MUST make a countersink of 90° for metric and 82° for inch flat heads, as wide as the head measured to its sharp edge, so that the head is flush or slightly below the face.
C5: A-EVAL-1 MUST use Normal unless the member chooses otherwise, and change every size of the hole when the screw changes.
C6: A-EVAL-1 MUST refuse a counterbore or countersink deeper than the part less 1 mm, and give the reason.
C7: A-UI-1 MUST show the hole's and the head's sizes and mark any the member typed over as their own.
V1: The check values are met, angles and depths are right, and the sizes follow the screw.
