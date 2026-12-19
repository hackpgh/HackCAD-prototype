---
id: TC-2
title: Stepping the number of sides
verifies: [C4, C5]
---

Qt Test, shell.

**Given** an open sketch and the Polygon tool, its centre clicked.

**When** Up is pressed twice, + clicked once, Down pressed once, and the corner clicked; then a new polygon is begun; then Down is pressed until the count stops.

**Then** the preview has 8, then 9, then 8 sides, the corner stays under the pointer, and the polygon is drawn with 8 sides; the next polygon starts at 8; the count stops at 3.
