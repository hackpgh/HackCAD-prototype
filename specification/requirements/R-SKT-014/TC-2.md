---
id: TC-2
title: A grid of holes
verifies: [C2, C4, C5]
---

Framework: GoogleTest, `sketch_pattern.a_grid_follows_its_original`.

**Given** a Ø3.4 circle at (0,0).

**When** it is patterned 2 along X and 2 along Y at 31 mm, and then the diameter becomes 4.5.

**Then** there are four circles at (0,0), (31,0), (0,31) and (31,31), and all become Ø4.5.
