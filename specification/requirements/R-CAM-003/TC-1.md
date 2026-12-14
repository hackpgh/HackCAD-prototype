---
id: TC-1
title: Coordinates follow the zero
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 100 x 60 x 20 mm blank with a hole at its exact centre, 20 mm deep from the top.

**When** the zero is top front-left, then top centre, then bottom front-left.

**Then** the hole is at (50, 30) from Z 0 to -20, then at (0, 0) from Z 0 to -20, then at (50, 30) from Z 20 to 0.
