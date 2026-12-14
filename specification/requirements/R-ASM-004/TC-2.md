---
id: TC-2
title: A closed loop
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a four-bar linkage of 6, 30, 18 and 28 mm with four revolute joints.

**When** the crank is turned through 360 degrees in steps of 5 degrees, forwards and back.

**Then** the loop closes at each step within 0.001 mm, the rocker never swaps sides, and it ends where it started.
