---
id: TC-3
title: A body like any other
verifies: [C8, C9]
---

**Runner.** GoogleTest (core)

**Given** the ramp with smoothing and a 5 mm edge fade.

**When** it is trimmed to a circle and a pocket is cut into it.

**Then** the result is a valid body, and no point is above 0 or below -10 mm before the pocket.
