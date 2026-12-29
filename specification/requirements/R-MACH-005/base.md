---
id: R-MACH-005
title: Clearance holes, counterbores and countersinks
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 5
source: [F-MACH-3.C2, F-MACH-3.AC2, F-MACH-3.AC3]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1]
design: [SCR-MACH-03.E1, SCR-MACH-03.E5, SCR-MACH-03.E6, SCR-MACH-03.S2, UXR-MACH-001]
requires: [R-MACH-004]
hash: a593abbefd43
pins: [specification@0.21.3]
---

C1: A-LIB-1 MUST hold for each metric size of R-MACH-004 the clearance holes Close, Normal and Loose of ISO 273 (fine, medium and coarse), and for each inch size those of ASME B18.2.8.
C2: A-LIB-1 MUST hold for each size the head diameter and height of its socket head screw, its counterbore diameter, and the head diameter of its flat head screw.
C3: A-EVAL-1 MUST make a counterbore with the table's diameter and as deep as the head is high.
C4: A-EVAL-1 MUST make a countersink of 90° for metric and 82° for inch flat heads, as wide as the head, so that the head is flush.
C5: A-EVAL-1 MUST use Normal unless the member chooses otherwise, and change every size of the hole when the screw changes.
C6: A-EVAL-1 MUST refuse a counterbore or countersink deeper than the part less 1 mm, and give the reason.
C7: A-UI-1 MUST show the hole's and the head's sizes and mark any the member typed over as their own.
V1: The check values are met, angles and depths are right, and the sizes follow the screw.
<!-- file: TC-1.md -->
---
id: TC-1
title: Clearance holes
verifies: [C1, C5]
---

GoogleTest.

**Given** the table above,
**when** each size is looked up, and then a hole for M5 is made without a choice and changed to M6,
**then** all fifteen values match, and the hole is 5.5 and then 6.6 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Countersinks
verifies: [C4]
---

GoogleTest.

**Given** a 3/4 in plate, a #10 and an M5 flat head,
**when** both countersinks are made,
**then** the cones are 82° and 90° ± 0.01°, and their diameters at the face equal the head diameters in the library.
<!-- file: TC-3.md -->
---
id: TC-3
title: Counterbore
verifies: [C2, C3, C6, C7]
---

GoogleTest for geometry, Qt Test for the mark.

**Given** an M6 socket head screw (head height 6 mm) and plates of 20 mm and 6.5 mm,
**when** a counterbored hole is made in both, and its diameter then typed as 12 in the first,
**then** the first has a recess 6 deep with the library's diameter, and after typing shows 12 and "own size"; the second is refused, naming 1 mm.
<!-- file: prose.md -->
**Requirement.** Choose the screw, and the hole for it follows. A clearance hole comes as Close, Normal or Loose; Normal is the usual one. A counterbore for a socket head screw is as deep as the head is high. A countersink for a flat head is 90° for metric screws and 82° for inch ones, wide enough that the head is flush. Change the screw and all sizes change. Any of them can be typed over and is then marked as the member's own. A head recess that would leave less than 1 mm of material is refused.

Check values for ISO 273 clearance holes:

| Screw | Close | Normal | Loose |
|---|---|---|---|
| M3 | 3.2 | 3.4 | 3.6 |
| M4 | 4.3 | 4.5 | 4.8 |
| M5 | 5.3 | 5.5 | 5.8 |
| M6 | 6.4 | 6.6 | 7 |
| M8 | 8.4 | 9 | 10 |

**Rationale.** SRC-20#p21 says that #10 flat heads are made for 82°. Head sizes come from ISO 4762 and ISO 10642 (metric) and ASME B18.3 (inch); counterbore diameters from DIN 974-1, for example 11 mm for M6. All head and counterbore sizes and the inch clearance holes are **to verify against the standard**. The 1 mm limit is assumed.

**Verification.** GoogleTest on the check values and on geometry.
