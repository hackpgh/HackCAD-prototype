---
id: TC-4
title: Bad input
verifies: [C1, C2, C10]
---

**Runner.** GoogleTest (core)

**Given** an outline layer with a 0.3 mm gap, and depths of 0.01 and 0.8 mm.

**When** a job is requested.

**Then** the layer and the place are named, and both depths are refused.
