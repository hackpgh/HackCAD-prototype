---
id: TC-6
title: Sizes are solved
verifies: [C3, C7]
---

Framework: GoogleTest.

**Given** a triangle with its first corner locked at (0,0) and its first side horizontal, a circle, and a point.

**When** the first side is set to 50, the second to 40 and the angle between them to 90°; the circle is set to a diameter of 22 and the point to a horizontal distance of 10 and a vertical distance of 15 from (0,0).

**Then** the third side measures 64.0312 mm, the circle's radius is 11, and the point lies at 10 and 15 from the corner, each within 1e-6 mm of the exact value.
