---
id: TC-1
title: 51 degrees
verifies: [C1, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the linkage 6, 30, =rocker_l (18), 28.

**When** 51 degrees is asked for, and the proposal is accepted.

**Then** 15.0 mm is proposed with a swing of 51.0, rocker_l is still 18 before the acceptance, and 15 afterwards.
