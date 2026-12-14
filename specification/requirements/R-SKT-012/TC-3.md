---
id: TC-3
title: Add and remove points
verifies: [C4]
---

Framework: GoogleTest.

**Given** the four-point spline.

**When** a point is added between the second and the third, and then points are removed until removal is refused.

**Then** the counts go 5, 4, 3, 2, and the next removal is refused.
