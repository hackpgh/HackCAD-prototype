---
id: TC-2
title: A hexagon
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** the Polygon tool with 6 sides, its centre at the origin and a corner at (10,0).

**When** the polygon is made, and then a corner is dragged to (12,0).

**Then** it has six sides of 10 mm, and after the drag six sides of 12 mm.
