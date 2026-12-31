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
pins: [specification@0.21.4]
---

C1: A-EVAL-1 MUST build a pocket for a battery reference on a floor with ribs 4 mm high and two strap slots, with 1 mm of clearance to the battery on each side to start.
C2: A-ELEC-1 MUST report the smallest distance from the pocket to the board and its parts, as an error below 0 and a warning below 1 mm.
C3: A-ELEC-1 MUST report as a warning each edge sharper than 90° (inner angle) and each screw or insert whose point lies within 5 mm of the battery, with its name.
C4: A-ELEC-1 MUST keep three points to confirm for every battery: protected cell, fuse fitted, no sharp edges near the pocket.
C5: A-ELEC-1 MUST report a warning with the number of points confirmed until all three are, and clear them when the battery part is exchanged.
V1: A new 4000 mAh pocket reads "Battery: 0 of 3 points confirmed" and passes only after all three are ticked.
<!-- file: TC-1.md -->
---
id: TC-1
title: Pocket and distances
verifies: [C1, C2, C3]
---

GoogleTest.
Given a 60 × 40 × 8 mm battery on a flat floor, when a pocket is made, then the space between the ribs is 62 × 42 mm, the ribs are 4 mm high and there are two strap slots.
Given a board 1.2 mm above the battery, then the distance is 1.2 mm without a warning; at 0.5 mm it is a warning.
Given a screw whose point ends 3 mm from the battery, then a warning names that screw; at 6 mm there is none.
<!-- file: TC-2.md -->
---
id: TC-2
title: The checklist (S6 step 18)
verifies: [C4, C5]
---

Qt Test.
Given the handheld with a LiPo 4000 mAh pocket, when Design check is clicked, then a warning reads "Battery: 0 of 3 points confirmed".
When all three are ticked and it is run again, then the row is OK, also after reopening the project; when the battery is exchanged for another, then it reads 0 of 3 again.
<!-- file: prose.md -->
**Requirement.** A battery dragged in as a reference can have a pocket built around it: ribs 4 mm high and two slots for a strap, with 1 mm of room on every side. The panel shows the distance to the board.

Every battery has a checklist with three points to confirm: the cell is protected, a fuse is fitted, and no sharp edges are near the pocket. Design check shows a warning until all three are ticked. Exchanging the battery clears the ticks. Screws and sharp edges within 5 mm of the battery are found and named, to help with the third point, but the member confirms it.

**Rationale.** LiPo cells swell with age, and a punctured or shorted cell can catch fire. The model cannot know whether a cell is protected, so it asks (UF-61). The clearance and rib height are the tutorial's; the 5 mm and the warning below 1 mm are assumed.

**Verification.** Core tests measure the pocket and place a screw too close. A shell test ticks the list.
