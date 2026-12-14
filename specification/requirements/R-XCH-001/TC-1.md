---
id: TC-1
title: A 20 mm cube
verifies: [C1, C2, C5, C6]
---

GoogleTest, core.

**Given** a 20 mm cube with one corner at the origin.
**When** it is exported twice in binary, once in ASCII and once in inches.
**Then** the two binary files are identical, 684 bytes long, with 12 triangles and a signed volume of 8,000 mm³; the ASCII file begins with `solid` and gives the same triangles; and the inch file spans 0.7874 within 1e-4.
