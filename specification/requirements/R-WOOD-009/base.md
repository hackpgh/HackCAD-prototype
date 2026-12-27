---
id: R-WOOD-009
title: Drawers for an opening
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 9
source: [F-WOOD-4.C3, F-WOOD-4.C4, F-WOOD-4.AC3, F-WOOD-4.AC5]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1, M-FEAT-1]
design: [DLG-WOOD-01.E4, DLG-WOOD-01.E5, DLG-WOOD-01.E6, DLG-WOOD-01.E7, DLG-WOOD-01.S3]
requires: [R-WOOD-008]
hash: 14db783bb27c
pins: [specification@0.21.1]
---

C1: A-EVAL-1 MUST make each drawer box as wide as the opening less the slides' gap on both sides, and as long as the slides.
C2: A-LIB-1 MUST give every drawer slide its length, gap per side and travel, and ship a side-mount slide of 22 in with a gap of 1/2 in.
C3: A-EVAL-1 MUST divide the height among 1 to 12 drawers, equally for Even, and for Graduated in the proportion n, n + 1, n + 2 and on from the top, where n is the number of drawers.
C4: A-EVAL-1 MUST make overlay fronts reach 3/8 in over the opening on every outer side and inset fronts stay 1/8 in inside it, with 1/8 in between fronts in both cases.
C5: A-EVAL-1 MUST make each box from 1/2 in plywood with rabbet joints by default, with a 1/4 in bottom in a groove, and 1 in lower than its front.
C6: A-EVAL-1 MUST add the fronts and boxes as cut parts and one pair of slides per drawer as bought parts, and follow the cabinet's size.
C7: A-EVAL-1 MUST refuse slides that need more than the inside depth less 1/2 in, and name the longest shorter slide in the library.
C8: A-UI-1 MUST show each choice of heights and fronts as a picture, and the opening in section with its gaps named while a choice is hovered.
V1: The mill stand's three drawers have the expected widths and heights and follow the cabinet.
<!-- file: TC-1.md -->
---
id: TC-1
title: The mill stand's drawers
verifies: [C1, C2, C3, C4]
---

GoogleTest.

**Given** the cabinet of R-WOOD-008.TC-1 (opening 19.58 × 25.58 in), 3 graduated drawers, 22 in slides with a 1/2 in gap, and overlay fronts,
**when** the drawers are made,
**then** boxes are 18.58 wide and 22 long; fronts are 20.33 wide and 6.52, 8.693 and 10.867 high from the top (3 : 4 : 5 of 26.08), ± 0.001 in.
<!-- file: TC-2.md -->
---
id: TC-2
title: Parts, and following the cabinet
verifies: [C5, C6]
---

GoogleTest.

**Given** those drawers,
**when** the parts are listed, and the cabinet's width then grows by 3 in,
**then** there are 3 fronts and 3 boxes of 5 parts as cut, and 3 pairs of slides as bought; box heights are the front's less 1 in; and boxes become 21.58 wide.
<!-- file: TC-3.md -->
---
id: TC-3
title: Slides too long
verifies: [C7]
---

GoogleTest.

**Given** a cabinet with 20 in of inside depth and slides of 22, 18 and 16 in in the library,
**when** the 22 in ones are chosen,
**then** they are refused and 18 in is named.
<!-- file: TC-4.md -->
---
id: TC-4
title: Pictures and section
verifies: [C8]
---

Qt Test.

**Given** the Drawers window,
**when** the test hovers Graduated and Overlay,
**then** each choice has a picture and a name, and the section shows the labels "1/2 in slide gap" and "3/8 in overlay".
<!-- file: prose.md -->
**Requirement.** Click the cabinet's opening and say how many drawers (1 to 12). Each box is exactly the opening less the gap of the chosen slides on both sides, and as long as the slides. Heights are even, or graduated with the smallest on top; for three drawers the heights are in the proportion 3 : 4 : 5. Overlay fronts cover 3/8 in around the opening; inset fronts sit 1/8 in inside it; neighbouring fronts are 1/8 in apart. Boxes are 1/2 in plywood with rabbets and a 1/4 in bottom, and 1 in lower than their front. Boxes and fronts go to the cut list, slides to the shopping list. Slides that are too long for the cabinet are refused and a shorter one is named. Choices are shown as pictures, with a section of the opening that names each gap.

**Rationale.** For the mill stand (SRC-23#p7) the opening is 19.58 in wide, so a box is 18.58 in. The proportion for graduated drawers, the gaps between fronts, the box height and the 1/2 in behind the slides are assumed.

**Verification.** GoogleTest for sizes, Qt Test for pictures.
