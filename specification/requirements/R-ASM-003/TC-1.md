---
id: TC-1
title: 500 parts
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a generated assembly of 500 instances from 40 sources with 2 million triangles on the CI reference machine.

**When** it is turned for 10 s, and then one part is dragged along a slider for 5 s.

**Then** at least 95% of the frames take 33 ms or less, the drag steps take 33 ms or less, and 40 meshes are in memory.
