---
id: R-ELEC-008
title: Board outline, layers and parts
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 8
source: [F-ELEC-2.C1, F-ELEC-2.C9, F-ELEC-2.AC1, F-ELEC-2.AC2, SRC-19#p6, SRC-19#p7, SRC-19#p8]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [DLG-ELEC-01.E2, DLG-ELEC-01.I2, SCR-ELEC-02.E2, SCR-ELEC-02.E3, SCR-ELEC-02.E4, SCR-ELEC-02.E5, SCR-ELEC-02.S1, SCR-ELEC-02.I1, SCR-ELEC-02.I2, SCR-ELEC-02.I3, SCR-ELEC-02.A1]
hash: d491da3b7391
pins: [specification@0.21.3]
---

C1: A-ELEC-1 MUST create a milled board with an outline, one or two copper layers, two silkscreen layers, one drill layer and a thickness of 1.6 mm unless another is given, and refuse more than two copper layers.
C2: A-ELEC-1 MUST accept as outline a rectangle with a corner radius from 0 to half its shorter side, or one closed sketch profile, and refuse others with `outline_not_valid`.
C3: A-ELEC-1 MUST place each part by the centre of its footprint at X and Y from the board's centre, with a rotation and the side top or bottom, exact to 0.001 mm.
C4: A-LIB-1 MUST give each electronic library part a footprint with pad positions, pad sizes, drill sizes, outline on the silkscreen, pin numbers and pin names.
C5: A-ELEC-1 MUST mirror the footprint of a part on the bottom side left to right and put its surface pads on the bottom copper.
C6: A-ELEC-1 MUST turn a library connector to face outward and put its edge on the outline when it is dropped within 3 mm of the outline.
C7: A-ELEC-1 MUST refuse a via on a board with one copper layer.
C8: A-ELEC-1 MUST keep areas marked as keep-out free of traces, vias and pads, and report those that are inside as design errors.
C9: A-UI-1 MUST take width, height and corner radius while the outline is dragged, moving to the next field with Tab, and give a new board the fabrication process CNC.
C10: A-UI-1 MUST show dashed guides when the centre of a dragged part lines up within 0.5 mm with another part's centre, and snap to them.
V1: A 220 × 88 mm board with 22 mm corners has an area of 18,944.5 mm² and a stick typed at X −92, Y 22 is exactly there.
<!-- file: TC-1.md -->
---
id: TC-1
title: Outline and layers
verifies: [C1, C2, C7]
---

GoogleTest.
Given a 220 × 88 mm rectangle with radius 22 and 2 layers, then the area is 18,944.5 ± 0.1 mm² and the thickness 1.6 mm.
When the radius is 45, or a sketch with a 0.1 mm gap is used, then the result is `outline_not_valid`.
When 3 copper layers are asked for, then it is refused.
When a via is added to a one-layer board, then it is refused; on a two-layer board it joins both layers.
<!-- file: TC-2.md -->
---
id: TC-2
title: Placing parts
verifies: [C3, C4, C5, C6, C8]
---

GoogleTest.
Given that board, when the stick is placed at X −92, Y 22, then the saved and reopened position is −92.000, 22.000.
When a part with pads at x = −2 and x = +2, pad 1 at −2, is put on the bottom at X 10, then pad 1 is at X 12 seen from the top, and a surface pad is on the bottom copper.
When a USB-C connector is dropped 2 mm inside the lower edge, then its edge lies on the outline and it faces down; dropped 5 mm inside, then it stays there.
Every part on the Boards, Controls and Power shelves has at least one pad, and no two of its pins share a number.
When a trace crosses a keep-out area, then the design check lists one keep-out error.
<!-- file: TC-3.md -->
---
id: TC-3
title: Draw the handheld board (S6 steps 2 to 5)
verifies: [C9, C10]
---

Qt Test.
Given a new Electronics project, when Board, Draw a board here and Continue are clicked, a rectangle is dragged and 220, Tab, 88, Tab, 22 and OK are entered, then the tree shows the board with the CNC chip.
When Select is dragged to 0.3 mm from the height of Start, then a dashed guide is shown and it is dropped at exactly the same Y.
When the Pi is selected and F is pressed, then its side reads Bottom and it is drawn dashed.
<!-- file: prose.md -->
**Requirement.** A board drawn in HackCAD has an outline, one or two copper layers, silkscreen on both sides, and a drill layer. It is 1.6 mm thick unless the member says otherwise. More than two copper layers are refused.

- The outline is a rectangle with rounded corners (radius up to half the shorter side) or a closed sketch. Width, height and radius can be typed while dragging, with Tab between them.
- Parts come from the library with their footprint: pads, drills, silkscreen outline, pin numbers and names. Their position is measured from the board's centre, for example X −92, Y 22, and is exact.
- A part can be on the top or the bottom. On the bottom its footprint is mirrored and its surface pads are on the bottom copper. It is drawn dashed while the top is shown.
- A connector dropped within 3 mm of the edge turns to face outward and sits on the outline.
- Dashed guides appear when a part lines up with another to within 0.5 mm.
- Vias exist only on two-layer boards. Keep-out areas stay free of copper, and copper inside them is a design error.

The board appears in the tree with the CNC chip.

**Rationale.** The limit of two layers keeps the board tool small; larger designs use KiCad (SRC-15#p61). The centre as zero point follows from the tutorial's X −92 on a 220 mm board. The 3 mm, 0.5 mm and 1.6 mm values are assumed.

**Verification.** Core tests check the outline area, placement, mirroring and refusals. A shell test draws the handheld's board as in steps 3 to 5 of its tutorial.
