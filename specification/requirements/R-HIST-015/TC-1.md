---
id: TC-1
title: Lists for three kinds of faces
verifies: [C1, C2]
---

GoogleTest.

**Given** Sketch 1, Extrude 1, Fillet 2 on a vertical edge, Hole 3 in the top, Pattern 4 of the body (2 copies).

**When** the list is requested for the round, the top face and the round of the second copy.

**Then** Fillet 2, Extrude 1, Sketch 1; then Hole 3, Extrude 1, Sketch 1; then Pattern 4, Fillet 2, Extrude 1, Sketch 1.
