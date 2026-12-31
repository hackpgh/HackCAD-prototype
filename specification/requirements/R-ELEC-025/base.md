---
id: R-ELEC-025
title: Reference board typed from measurements
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 25
source: [F-ELEC-9.C4, F-ELEC-9.AC4, F-ELEC-9.AC5, SRC-23#p13]
requires: [R-ELEC-011]
constrained_by: [A-ELEC-1, A-PRM-1, A-UI-1]
design: [DLG-ELEC-01.E6, DLG-ELEC-01.I4, DLG-ELEC-07.E1, DLG-ELEC-07.E2, DLG-ELEC-07.E3, DLG-ELEC-07.E4, DLG-ELEC-07.S1, DLG-ELEC-07.I1, DLG-ELEC-07.I2, DLG-ELEC-07.A1]
hash: 5b3af892a08c
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST create a reference board from length, width, thickness (1.6 mm to start), mounting holes, ports, and the tallest part above and below.
C2: A-ELEC-1 MUST place four holes given by their spacing in both directions centred on the board, and let each be moved afterwards.
C3: A-ELEC-1 MUST place a port by its edge, the distance along that edge, its width, its height and its height above the board.
C4: A-ELEC-1 MUST refuse a hole that is not completely inside the outline, naming it.
C5: A-PRM-1 MUST accept sizes in any unit and keep the text that was typed, whatever the project's unit.
C6: A-ELEC-1 MUST give the reference board the mode Reference, so that it is left out of exports and the BOM, and offer it to enclosures like any other board.
V1: 100 × 70 mm with holes 92 × 62 mm apart puts the holes 4 mm from each edge, also in an inch project.
<!-- file: TC-1.md -->
---
id: TC-1
title: Holes and ports
verifies: [C1, C2, C3, C4]
---

GoogleTest.
Given 100 × 70 mm with holes of 3.2 mm, 92 × 62 mm apart, then the holes are at (4, 4), (96, 4), (4, 66) and (96, 66) from a corner.
When a port of 12 × 6 mm is put 20 mm along the left edge, 1 mm above the board, then the common form has that port facing left.
When the spacing is 99 × 62 mm, then the holes are refused and named.
<!-- file: TC-2.md -->
---
id: TC-2
title: Inch project (S1 step 12)
verifies: [C5, C6]
---

Qt Test.
Given an inch project, when Insert part ▸ Reference board is opened and "100 mm" and "70 mm" are typed, then the board is 100.00 mm long and the field still reads "100 mm" after reopening the dialog.
And the board has the mode chip Reference, is missing from the BOM, and can be picked in Enclosure.
<!-- file: prose.md -->
**Requirement.** A board that is in no library is described by a few measurements: length, width, thickness, mounting holes, ports and the height of its tallest part. Four holes are given by their spacing and are centred, so a 100 × 70 mm board with holes 92 × 62 mm apart has them 4 mm from each edge. Each hole can be moved afterwards. A hole outside the board is refused.

Ports are added by clicking an edge and typing width, height and height above the board.

Sizes can be typed in any unit. An inch project accepts "100 mm" and keeps it as typed. The board is a reference: it is not exported or listed as a part to buy, but enclosures use it like any other board.

**Rationale.** The mill's own controller is not in the library, and these few numbers are enough for standoffs and openings (SRC-23#p13).

**Verification.** Core tests compute the hole positions and refusals. A shell test repeats the first half of step 12 of the mill stand in an inch project.
