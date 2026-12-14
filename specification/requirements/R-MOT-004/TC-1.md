---
id: TC-1
title: Geometry
verifies: [C1, C2, C4]
---

**Runner.** GoogleTest (core)

**Given** the 20 and 60 tooth pair at module 1 with 0.1 mm backlash.

**When** it is made.

**Then** the outer diameters are 22 and 62 mm, the flanks are within 0.01 mm of the involute, and the bodies do not overlap.
