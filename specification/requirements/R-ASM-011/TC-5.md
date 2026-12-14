---
id: TC-5
title: The other constraints
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** parts for concentric, align, symmetric, angle and lock position, each from a random start.

**When** each constraint is applied.

**Then** it holds within 0.001, and it removes 2, 1, 3, 1 and 3 free movements.
