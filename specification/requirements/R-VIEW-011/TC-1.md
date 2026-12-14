---
id: TC-1
title: Distances in a box
verifies: [C1, C5, C9]
---

GoogleTest, core.

**Given** a box 40 × 20 × 10 mm with one corner at the origin.
**When** two opposite corners are measured, then the top and bottom faces, then one corner and the opposite 40 mm edge of the far side.
**Then** the first gives 45.8258 mm with 40, 20 and 10 along X, Y and Z; the second gives 10 mm and no angle; the third gives 22.3607 mm; each within 0.0001 mm.
