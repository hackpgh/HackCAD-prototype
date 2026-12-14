---
id: TC-1
title: Half sphere
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a half sphere of radius 20 mm on a plate.

**When** a map is made from above at true scale and then at 10 mm.

**Then** the height 10 mm from the centre is 17.321 mm within 0.02, and then 8.660 mm.
