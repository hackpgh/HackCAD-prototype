---
id: R-WOOD-008
title: Cabinet from its outside size
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 8
source: [F-WOOD-4.C1, F-WOOD-4.C2, F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC5]
constrained_by: [A-EVAL-1, A-UI-1, M-FEAT-1]
design: [DLG-WOOD-01.E1, DLG-WOOD-01.E2, DLG-WOOD-01.E3, DLG-WOOD-01.S1, DLG-WOOD-01.S2, DLG-WOOD-01.I2, DLG-WOOD-01.I3, DLG-WOOD-01.I1, DLG-WOOD-01.A1]
requires: [R-WOOD-005]
hash: 668324fe066e
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST make from width, depth, height and a sheet stock five parts: left and right side, top, bottom and back, whose outer size is exactly the given one.
C2: A-EVAL-1 MUST make the sides depth × height, put the bottom in a dado and the top in a rabbet of the sides, both 1/4 in deep, and put the back in a groove 1/4 in deep and 1/4 in from the rear edge in all four.
C3: A-EVAL-1 MUST use the project stock for the panels and 1/4 in plywood for the back by default, and keep every part's stock, process and grain, with the grain of the sides running upwards.
C4: A-EVAL-1 MUST accept expressions for the three sizes and rebuild all panels when they change.
C5: A-EVAL-1 MUST let one panel's stock, size offset or joint be changed on its own, and keep that change when the cabinet is resized.
C6: A-UI-1 MUST list the five panels after OK, each with Edit joint and Edit panel, and highlight the panel of the row under the pointer.
C7: A-EVAL-1 MUST refuse a size at which the inside is not greater than 0 in any direction, and name the smallest that works.
V1: The mill stand's cabinet has the expected panel sizes, resizes as a whole, and keeps single changes.
<!-- file: TC-1.md -->
---
id: TC-1
title: The mill stand's cabinet
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** birch plywood 3/4 in (0.71) as project stock, a 1/4 in back with actual thickness 0.25 in, and 21 × 26 × 27 in,
**when** the cabinet is made,
**then** there are five cut parts; the sides are 26 × 27; top and bottom are 20.08 in long (21 − 2 × 0.71 + 2 × 0.25); the back is 20.08 × 26.08; the grooves for top and bottom are 0.71 wide; the outer box is exactly 21 × 26 × 27; overlap is 0.
<!-- file: TC-2.md -->
---
id: TC-2
title: Resize and keep a change
verifies: [C4, C5]
---

GoogleTest.

**Given** that cabinet with width `mill_w + 2*clear`, and its bottom changed to 1/2 in plywood,
**when** mill_w goes from 17 to 20,
**then** the outer width is 24, the top 23.08 long, and the bottom is still 1/2 in plywood in a groove of its thickness.
<!-- file: TC-3.md -->
---
id: TC-3
title: The panel list
verifies: [C6]
---

Qt Test.

**Given** the cabinet just made,
**when** the test hovers each row and clicks Edit panel on Top,
**then** there are five rows, the matching body is highlighted for each, and the panel of Top opens.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too small
verifies: [C7]
---

GoogleTest.

**Given** 0.71 in stock,
**when** a width of 1.4 in is typed,
**then** it is refused and the message names a width above 1.42 in.
<!-- file: prose.md -->
**Requirement.** Cabinet makes five panels from an outside size: two sides, a top, a bottom and a back. The sides are as deep and as high as the cabinet. The bottom sits in a dado and the top in a rabbet of the sides, each 1/4 in deep. The back, from 1/4 in plywood, sits in a groove 1/4 in deep, 1/4 in from the rear edge. For the mill stand, 21 wide, 26 deep and 27 high in 0.71 in birch plywood, this gives sides of 26 × 27, and a top and bottom 20.08 in long. Sizes can be formulas. After OK, a list shows the five panels; pointing at a row highlights the panel, and each has Edit joint and Edit panel. A panel changed on its own keeps its change when the cabinet is resized. Sizes that leave no room inside are refused.

**Rationale.** Outside size, dado and rabbet, and the back in a groove are from SRC-23#p6; the list from UF-02. The 1/4 in depths and the groove's position are assumed.

**Verification.** GoogleTest for sizes, Qt Test for the list.
