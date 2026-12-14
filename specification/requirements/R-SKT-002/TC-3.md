---
id: TC-3
title: Directions of motion
verifies: [C3]
---

Framework: GoogleTest.

**Given** the rectangle above with its lower left corner locked and its width set to 50, but no height.

**When** the top edge's directions are read.

**Then** exactly one is reported, the unit vector (0, 1) or (0, −1).
