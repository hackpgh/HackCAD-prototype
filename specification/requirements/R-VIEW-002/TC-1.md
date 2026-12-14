---
id: TC-1
title: Standard views
verifies: [C5, C7]
---

Qt Test, shell.

**Given** a box in an arbitrary view.
**When** 1 to 7 are pressed in turn with time to settle, and then each face of the cube is clicked.
**Then** the view direction is along −/+ the matching axis within 0.01°, and along (−1, 1, −1) normalised for isometric, looking from front-right-top; each move ends within 300 ms; and keys and cube agree.
