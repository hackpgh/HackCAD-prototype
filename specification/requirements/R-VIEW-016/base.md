---
id: R-VIEW-016
title: A grid on the ground plane shows the size of things
status: active
version: 0.13.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 16
source: [F-VIEW-1.C10, F-VIEW-1.AC15, F-VIEW-1.AC4, SRC-38]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-VIEW-001, R-VIEW-002]
design: [SCR-SHELL-06.E12, SCR-SHELL-06.E13, SCR-SHELL-06.S2, SCR-SHELL-06.S7, SCR-SHELL-06.I15, SCR-SHELL-04.E2]
hash: 3383e11a3b59
---

C1: A-REND-1 MUST draw, in the 3D view while no sketch is open, a grid on the Top plane (z = 0) whose lines pass through the origin, depth-tested so that bodies hide it, 1 px wide in the theme's grid colour.
C2: A-REND-1 MUST draw the grid's line along the X axis in the axis red and its line along the Y axis in the axis green, each at 50 % opacity.
C3: A-REND-1 MUST space the grid's lines by the smallest step of the project's units (millimetres, decimal inches or inch fractions) that keeps them at least 20 px apart at the point where the view's centre meets the Top plane, as the sketch grid of R-SKT-015 C3 does, and choose it again when the camera moves.
C4: A-REND-1 MUST draw the grid over a square about that point of 1.5 times the view's diagonal, fading from full strength to nothing over its outer quarter.
C5: A-REND-1 MUST fade the grid out as the view direction comes within 10° of the Top plane, and draw none within 3°.
C6: A-UI-1 MUST show in the status bar's units, while the grid is drawn, its step in the project's units, such as "in · 1/32 · grid 1 in" or "mm · 0.01 · grid 10 mm".
C7: A-UI-1 MUST offer View ▸ Show grid, checked at first, which turns the grid off and on at once.
C8: A-UI-1 MUST store the choice of C7 per member, not in the project, so that it holds in every project they open.
C9: A-REND-1 MUST keep orbiting at 60 frames per second on the hardware floor with the grid drawn, as F-VIEW-1.AC4 asks without it.
V1: The grid is read from the view's layers for its plane, colours, step and extent at several zooms in each unit system; the status bar text is compared; the menu choice is read back after a restart.
<!-- file: TC-1.md -->
---
id: TC-1
title: The grid lies on the ground, behind bodies
verifies: [C1, C2, C9]
---

Framework: Qt Test.

**Given** a new Woodworking project with one 20 × 10 × 3/4 in board on the Top plane, in the isometric view.

**When** the view is drawn, and the board is orbited for 2 seconds.

**Then** the view has a grid layer whose lines lie in z = 0 and pass through the origin, depth-tested, 1 px wide in the theme's grid colour, the line along X in the axis red and the one along Y in the axis green at 50 % opacity; where the board lies over the grid, the board is drawn and the grid is not; orbiting stays at 60 frames per second on the hardware floor.
<!-- file: TC-2.md -->
---
id: TC-2
title: The step follows the zoom and the units
verifies: [C3, C4, C6]
---

Framework: Qt Test.

**Given** the project of TC-1 in inch fractions, and a new 3D print project in millimetres, each viewed from the top.

**When** each view is zoomed so that 1 in, and then 10 in, is about 100 px on screen; and the same for 10 mm and 100 mm.

**Then** neighbouring lines are at least 20 px apart in every case and the step is the smallest unit step that allows it; the status bar reads "in · 1/32 · grid 1/4 in" or the step chosen, and "mm · 0.01 · grid 10 mm" or the step chosen, and changes with the zoom; the grid covers 1.5 times the view's diagonal about the view's centre on the plane and fades over its outer quarter.
<!-- file: TC-3.md -->
---
id: TC-3
title: Looking along the ground, and in a sketch
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** the project of TC-1.

**When** the view is turned to the front view (looking along the Top plane), then to 7° above it, then a sketch is opened on the board's top face, then finished.

**Then** no grid is drawn in the front view; at 7° it is drawn faded; while the sketch is open only the sketch's own grid is drawn; after Finish sketch the ground grid is back.
<!-- file: TC-4.md -->
---
id: TC-4
title: Show grid is kept for the member
verifies: [C6, C7, C8]
---

Framework: Qt Test.

**Given** the project of TC-1 with View ▸ Show grid checked.

**When** Show grid is chosen, the app is restarted, and another project is opened; then Show grid is chosen again.

**Then** after the first choice no grid is drawn and the status bar shows no grid step; after the restart in the other project the item is unchecked and no grid is drawn, and the project file has no grid setting; after the second choice the grid is drawn again.
<!-- file: prose.md -->
**Requirement.** The 3D view shows a light grid on the ground, the Top plane (XY), so that a member can tell the size of what they draw at a glance (SRC-38). The lines are spaced in the project's units, and the spacing grows as the view zooms out so that the lines never crowd; the status bar names the spacing. The lines through the origin are tinted red and green as the X and Y axes are. The grid fades at its edge and when the view looks along the ground, bodies hide it, and it is not drawn while a sketch is open, which has its own. It is on at first and is turned off in the View menu, a choice kept for the member.

**Rationale.** The developer asked for a simple visual reference for the approximate size of a sketch. Newcomer aids are on by default in HackCAD, and controls inside the view stay few and small, so the switch is a menu item and the spacing is told in the status bar rather than written in the view.

**Notes for the builder.** The sketch canvas already draws a grid with `render::grid()` and `render::grid_step()` over the unit steps of `gridSteps()` (sketch_canvas.cpp); the ground grid uses the same, on the Top plane, as a layer of the viewport that is depth-tested and not `over`. The fade of C4 and C5 is the layer's opacity per line or a second, fainter layer at the edge; either meets the clause. The axis colours are those of the axis widget (SCR-SHELL-06.E7).

**Verification.** The grid is read from the view's layers for its plane, colours, step and extent at several zooms in each unit system; the status bar text is compared; the menu choice is read back after a restart.

- TC-1 (Qt Test): The grid lies on the ground, behind bodies.
- TC-2 (Qt Test): The step follows the zoom and the units.
- TC-3 (Qt Test): Looking along the ground, and in a sketch.
- TC-4 (Qt Test): Show grid is kept for the member.
