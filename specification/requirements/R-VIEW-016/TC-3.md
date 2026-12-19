---
id: TC-3
title: Looking along the ground, and in a sketch
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** the project of TC-1.

**When** the view is turned to the front view (looking along the Top plane), then to 7° above it, then a sketch is opened on the board's top face, then finished.

**Then** no grid is drawn in the front view; at 7° it is drawn faded; while the sketch is open only the sketch's own grid is drawn; after Finish sketch the ground grid is back.

Test: `viewport_grid_test` `outOfSightNearThePlaneAndInASketch`; the sketch is opened on the Top plane rather than on the board's face.
