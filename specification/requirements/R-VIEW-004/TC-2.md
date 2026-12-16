---
id: TC-2
title: Ghosts
verifies: [C4, C5]
---

Qt Test, shell, `viewport_bottom_test`: `ghostsOfWhatIsOnTheTop` for the picture, `sketchOnTheBottom` for the sketch. Which edges are ghosts is tested in `scene_tests` (`ghosts_test.cpp`). Until a command makes holes and slots, the sketch is tested with a block that stands on the plate: its ghosted corner, and then its edge projected in the top view.

**Given** the plate with a through hole and a 3/8 in deep slot from the top.
**When** the bottom view is opened, a sketch is started on the bottom face, and the pointer goes to the ghosted slot's corner; then the hole's edge is projected.
**Then** the slot shows as dashed lines, the pointer does not snap to it, and the projected circle's centre can be snapped to.
