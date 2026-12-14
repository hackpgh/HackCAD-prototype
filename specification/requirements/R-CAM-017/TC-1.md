---
id: TC-1
title: The router table
verifies: [C1, C2, C4, C7]
---

**Runner.** GoogleTest (core)

**Given** a 21 x 15 in blank with a 1/2 in margin.

**When** a setup flipped on X is added.

**Then** the pins are at (0.25, 7.5) and (20.75, 7.5) in, setup A starts with the pin holes 25.05 mm deep, setup B ends with the outline, and the recess centre at (x, y) in A lies at (x, 15 - y) in B.
