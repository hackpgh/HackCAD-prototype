---
id: TC-1
title: A tilted blank
verifies: [C1, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** an 80 x 60 mm area whose height falls by 0.4 mm over X, measured on 5 x 3 points.

**When** isolation at 0.1 mm is made.

**Then** every point of the path is 0.1 mm below the plane within 0.01, and drilling and the outline are not changed.
