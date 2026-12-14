---
id: TC-1
title: The handheld outline
verifies: [C1, C3, C4, C5, C6, C8]
---

Framework: GoogleTest.

**Given** a 240 × 105 rectangle locked to the origin, and the parameters r_corner = 12 and r_grip = 30.

**When** All the same with =r_corner; Top / bottom; group B to =r_grip; the top right corner split off and set to 4; then top right joined to top left again.

**Then** the radii (top left, top right, bottom left, bottom right) are 12,12,12,12; 12,12,12,12; 12,12,30,30; 12,4,30,30; 12,12,30,30. The split corner's letter is C, and the outline is 240 × 105 at every step.
