---
id: TC-1
title: Allowed and refused moves
verifies: [C1, C2, C4]
---

GoogleTest.

**Given** Sketch 1, Extrude 1, Fillet 2 (edge of Extrude 1), Hole 3 (top face of Extrude 1), Shell 4 (opens the bottom face).

**When** Hole 3 is moved before Fillet 2; Fillet 2 before Extrude 1; Extrude 1 behind Shell 4.

**Then** the first succeeds and gives the same volume within 0.001 mm³; the other two are refused with "Fillet 2 needs an edge made by Extrude 1". One undo restores the first order.
