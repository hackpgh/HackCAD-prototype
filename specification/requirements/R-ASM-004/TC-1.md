---
id: TC-1
title: Free movements
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** a cube joined to a still block by each of the six joints in turn.

**When** its free movements are counted, and it is pushed in every direction.

**Then** the counts are 0, 1, 1, 2, 3 and 3, and blocked directions move less than 0.001 mm or 0.001 degrees.
