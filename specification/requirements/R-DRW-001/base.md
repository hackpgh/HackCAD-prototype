---
id: R-DRW-001
title: Sheets, projection and scale
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 1
source: [F-DRW-1.C2, F-DRW-1.C3, F-DRW-1.AC1, F-DRW-1.AC2]
constrained_by: [A-DRW-1, A-UI-1, M-DRW-1]
design: [DLG-DRAW-01.E1, DLG-DRAW-01.E2, DLG-DRAW-01.E3, DLG-DRAW-01.E5, DLG-DRAW-01.S1, DLG-DRAW-01.S2, DLG-DRAW-01.E4, DLG-DRAW-01.E6, DLG-DRAW-01.I1, DLG-DRAW-01.I2, DLG-DRAW-01.A1, SCR-DRAW-01.I1]
hash: 268738bc80cb
pins: [specification@0.12.6]
---

C1: A-DRW-1 MUST support the sheets Letter 11 × 8.5 in, Tabloid 17 × 11 in, A4 297 × 210 mm and A3 420 × 297 mm, landscape or portrait.
C2: A-DRW-1 MUST place the four standard views as front, top, right and isometric; in third angle the top view is above the front view and the right view to its right, and in first angle the top view is below and the right view to its left.
C3: A-DRW-1 MUST place top, bottom and isometric views instead when the template asks for flat parts and the part is a plate with features on its bottom face, its thickness being less than a quarter of its width.
C4: A-DRW-1 MUST choose the largest scale at which all views fit with 10 mm between them and to the border and title block, from 1:1, 1:2, 1:4, 1:8, 1:16, 1:32, 1:64 in inch documents and 2:1, 1:1, 1:2, 1:5, 1:10, 1:20, 1:50, 1:100 in millimetre documents.
C5: A-DRW-1 MUST write the scale in the title block, and beside any view whose scale differs.
C6: A-DRW-1 MUST report a part that does not fit at the smallest scale, and name the next larger sheet when there is one.
C7: A-UI-1 MUST preselect Letter and third angle in inch documents and A4 and first angle in millimetre documents, unless the type profile says otherwise.
C8: A-UI-1 MUST disable Create sheet and show the reason when the project has no solid body.
V1: View positions, chosen scales and sheet sizes match the expected ones for known parts in both projections.
<!-- file: TC-1.md -->
---
id: TC-1
title: Third and first angle
verifies: [C1, C2]
---

GoogleTest.

**Given** a 60 × 40 × 20 bracket (X × Y × Z),
**when** an A4 landscape sheet is made in third angle, then in first angle,
**then** the paper is 297 × 210 mm; the top view (60 × 40) is above the front view (60 × 20) in the first and below in the second; the right view (40 × 20) is right, then left; centres are aligned within 0.001 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: The router table top
verifies: [C3, C4, C5]
---

GoogleTest.

**Given** a 20 × 14 × 3/4 in plate with two slots on top and a recess below, the Woodworking plan template, Letter landscape,
**when** a sheet is made,
**then** it has top, bottom and isometric views at 1:4, the top view measures 5 × 3.5 in on paper, and the title block reads "1:4".
<!-- file: TC-3.md -->
---
id: TC-3
title: Too big for the paper
verifies: [C6]
---

GoogleTest.

**Given** a 60 m long bar in a millimetre document,
**when** an A4 sheet is asked for,
**then** no sheet is made and the message names A3; asked for on A3, the message says it does not fit any sheet.
<!-- file: TC-4.md -->
---
id: TC-4
title: Defaults and empty project
verifies: [C7, C8]
---

Qt Test.

**Given** an inch project without bodies,
**when** New sheet opens, then after a box is extruded and it opens again,
**then** Letter and Third angle are selected both times; Create sheet is disabled with "Nothing to draw yet" the first time and enabled the second.
<!-- file: prose.md -->
**Requirement.** A sheet is Letter, Tabloid, A4 or A3, in landscape or portrait. It starts with four views: front, top, right and isometric. In third-angle projection the top view sits above the front view and the right view to its right; in first angle they swap to below and left. A flat part with features on its underside (a plate thinner than a quarter of its width) gets top, bottom and isometric views when the template asks for it, as the Woodworking plan and Shop drawing templates do. The scale is the largest standard one at which everything fits with 10 mm to spare: 1:1, 1:2, 1:4, 1:8, 1:16, 1:32 or 1:64 in inches; 2:1, 1:1, 1:2, 1:5, 1:10, 1:20, 1:50 or 1:100 in millimetres. It is written in the title block. A part too big for the smallest scale gets a message naming a larger sheet. Inch projects start with Letter and third angle, millimetre ones with A4 and first angle, unless the project type says otherwise.

**Rationale.** SRC-15#p11 places front, top, right and isometric views, while the router table tutorial (SRC-20#p16) shows top, bottom and isometric: the rule for flat parts satisfies both. Its quarter-width limit, the 10 mm gap and the scale lists are assumed; millimetre scales follow the series of ISO 5455.

**Verification.** GoogleTest for positions and scales; Qt Test for the dialog.
