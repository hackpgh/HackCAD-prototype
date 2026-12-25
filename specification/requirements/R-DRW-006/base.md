---
id: R-DRW-006
title: Section and detail views on sheets
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 6
source: [F-DRW-2.C1, F-DRW-2.C2, F-DRW-2.AC1]
constrained_by: [A-DRW-1, A-KERN-1, M-DRW-1]
design: [SCR-DRAW-01.S5, SCR-DRAW-01.I5]
requires: [R-DRW-002]
hash: 04a54e965a2a
pins: [specification@0.20.9]
---

C1: A-DRW-1 MUST make a section from a line through two points on a view, cutting the model with the plane through that line and square to the view.
C2: A-DRW-1 MUST hatch cut faces with lines at 45°, 3 mm apart on paper, and turn the hatching to 135° for the neighbouring body in an assembly.
C3: A-DRW-1 MUST label sections A-A, B-B and so on in the order they are made, skipping I, O and Q, and mark the cutting line with the letter and arrows that show the looking direction.
C4: A-DRW-1 MUST make a detail from a circle on a view at twice that view's scale or a scale the member sets, labelled "Detail B, 1:2" from the same series of letters.
C5: A-DRW-1 MUST move the cut with its view's geometry, so that a section through the centre of a hole stays through it when the hole moves.
C6: A-DRW-1 MUST refuse a line that does not cross the part, with "The line does not cross the part".
C7: A-DRW-1 MUST leave fasteners and shafts uncut when a section runs along their axis.
V1: A section of a known part has the right outline, hatching and label, and follows the model.
<!-- file: TC-1.md -->
---
id: TC-1
title: Section through the bit opening
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** the S3 model and a line across the top view through the centre of the opening, left to right,
**when** the section is made at 1:4,
**then** it is labelled A-A, shows 3/4 in of thickness, both slots 3/8 deep and the 7 in recess 3/8 deep, and every closed cut region is hatched at 45° with a 3 mm pitch.
<!-- file: TC-2.md -->
---
id: TC-2
title: Detail and letters
verifies: [C3, C4]
---

GoogleTest.

**Given** a view at 1:4 with sections made until H-H,
**when** one more section and one detail are added,
**then** they are J-J and "Detail K, 1:2", and the detail's circle of 20 mm is 40 mm on paper.
<!-- file: TC-3.md -->
---
id: TC-3
title: Follows the hole, refuses a miss
verifies: [C5, C6]
---

GoogleTest.

**Given** a section snapped to the opening's centre,
**when** the opening moves 1 in, and another line is drawn 2 in outside the part,
**then** the section still shows the opening at 1 1/2 in wide, and the second line gives the message and no view.
<!-- file: TC-4.md -->
---
id: TC-4
title: Bolts stay whole
verifies: [C7]
---

GoogleTest.

**Given** two plates joined by an M6 library bolt,
**when** a section runs along the bolt's axis,
**then** the plates are hatched in opposite directions and the bolt has no hatching.
<!-- file: prose.md -->
**Requirement.** Click two points across a view, and HackCAD cuts the part along that line and shows the cut. Cut faces are hatched at 45°, 3 mm apart; in an assembly the neighbouring part is hatched the other way. Sections are named A-A, B-B and so on, skipping I, O and Q, and the line on the first view carries the letter and arrows that show where you look from. A detail is a circle drawn on a view; what is inside is shown twice as large, or at a scale the member sets. If the line snaps to a hole's centre, the section moves with the hole. Bolts and shafts cut lengthwise are drawn whole, as is usual. A line that misses the part is refused with a message.

**Rationale.** The section through the bit opening shows slot depth and recess at once (SRC-20#p16). Hatching distance and letters follow common practice (ISO 128); the numbers are assumed.

**Verification.** GoogleTest on the cut outline.
