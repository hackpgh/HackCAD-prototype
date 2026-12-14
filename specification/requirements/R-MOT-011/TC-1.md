---
id: TC-1
title: The toaster
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** pivots 28 mm apart and lengths =crank_r, =coupler_l, =rocker_l of 6, 30 and 18 mm.

**When** the check is read, and rocker_l is changed to 15.

**Then** it is a crank-rocker that turns fully, with 43°, and then 51°.
