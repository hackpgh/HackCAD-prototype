---
id: TC-1
title: The carriage
verifies: [C1, C2, C3, C8]
---

**Runner.** GoogleTest (core)

**Given** a carriage on a rail with a slider from 0 to =travel, travel = 500, and four wheels fixed to it.

**When** it is dragged by -300 and by 2000 mm in one step each.

**Then** it stops at 0.000 and at 500.000, and the wheels go with it.
