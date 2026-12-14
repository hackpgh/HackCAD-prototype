---
id: TC-4
title: To face
verifies: [C2, C6]
---

GoogleTest.

**Given** two blocks, the second with a top at Z 30, and a region at Z 0 below it.

**When** the region is extruded to that top face; the second block becomes 10 mm higher; then it is moved aside.

**Then** the extrude ends at Z 30, then at Z 40, then fails with code end_not_met.
