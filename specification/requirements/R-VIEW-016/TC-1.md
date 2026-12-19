---
id: TC-1
title: The grid lies on the ground, behind bodies
verifies: [C1, C2, C9]
---

Framework: Qt Test.

**Given** a new Woodworking project with one 20 × 10 × 3/4 in board on the Top plane, in the isometric view.

**When** the view is drawn, and the board is orbited for 2 seconds.

**Then** the view has a grid layer whose lines lie in z = 0 and pass through the origin, depth-tested, 1 px wide in the theme's grid colour, the line along X in the axis red and the one along Y in the axis green at 50 % opacity; where the board lies over the grid, the board is drawn and the grid is not; orbiting stays at 60 frames per second on the hardware floor.

Test: `viewport_grid_test` `onTheGroundBehindTheBoard` (also at 200 %); the frame rate is held by the grid's share of a picture, a median under 4 ms.
