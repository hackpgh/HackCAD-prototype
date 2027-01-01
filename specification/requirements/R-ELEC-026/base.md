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
pins: [specification@0.21.4]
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
<!-- file: TC-1.md -->
---
id: TC-1
title: Sizes
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest.
Given the 100 × 70 mm reference board, 1.6 mm thick, with 4 holes and a tallest part of 15 mm, when it is enclosed, then there are two closed bodies, the base measures 106 × 76 mm, the inside height is 23.6 mm, and 4 standoffs are centred under the holes.
Given a 74 × 66 mm mounting plate, then the base measures 78 × 70 mm.
Given a board without holes, then there are 4 corner supports.
<!-- file: TC-2.md -->
---
id: TC-2
title: Lid, fan and limits
verifies: [C6, C7, C8]
---

GoogleTest.
Given a printer profile with a clearance of 0.2 mm and a smallest wall of 0.8 mm, then the snap lid's gap is 0.2 mm; with 0.3 mm in the profile it is 0.3 mm.
Given a 40 mm fan, then the lid has four screw holes on a 32 × 32 mm square.
When the wall is set to 0.6 mm, then it is refused with 0.8 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Follows the board
verifies: [C9]
---

GoogleTest.
Given an enclosed board, when the board is made 10 mm longer and a hole moves 5 mm, then the case is 10 mm longer and the standoff has moved 5 mm.
<!-- file: TC-4.md -->
---
id: TC-4
title: Enclose the mill's controller (S1 step 12)
verifies: [C10]
---

Qt Test.
Given the mill's reference board, when Enclosure is clicked, the board picked, Wall 2 mm, Fan 40 mm and Snap fit set and OK clicked, then History has one Enclosure feature and the tree shows a base and a lid with the print chip.
<!-- file: prose.md -->
**Requirement.** Enclosure builds a printable case around a board: a base with standoffs and a lid. It works for drawn, linked, proto and reference boards and for mounting plates.

- The wall is 2 mm and the gap around a board 1 mm, unless changed. A mounting plate has no gap. A 100 × 70 mm board therefore gets a case of 106 × 76 mm, and the slider's 74 × 66 mm plate one of 78 × 70 mm.
- The inside height is the standoffs, the board, its tallest part and 2 mm of room.
- A standoff stands under every mounting hole, for a screw or a heat-set insert. A board without holes rests on corner supports.
- The lid snaps on or is screwed, with the clearance of the member's printer.
- A 30 or 40 mm fan gets a grille and screw holes in the lid.
- A wall the printer cannot print is refused.

All values are filled in from the start, and the preview shows both bodies with the lid lifted. The case is one step in History and follows the board when it changes.

**Rationale.** The plate's 78 × 70 mm result is in the source and only works without a gap (SRC-27#p21). The 1 mm gap for boards, 2 mm of room, 5 mm standoffs and fan hole spacing are assumed; the latter are the usual sizes of such fans.

**Verification.** Core tests check the sizes, the bodies and an edit of the board. A shell test encloses the mill's controller as in step 12 of the mill stand.
