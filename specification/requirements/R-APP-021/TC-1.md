---
id: TC-1
title: Done means done
verifies: [C1, C2]
---

GoogleTest with a three-step test tutorial: sketch a 40 × 40 rectangle; extrude it 10 mm; fillet one edge 2 mm.

**Given** the tutorial at step 1.
**When** the rectangle is made by typing its size, the extrude by a command, and the extrude is then undone and redone.
**Then** steps 1 and 2 are done; step 2 becomes open after the undo and done after the redo; step 3 is the current one.
