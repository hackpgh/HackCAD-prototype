---
id: TC-1
title: Overlap, touch, gap
verifies: [C1, C2, C4]
---

**Runner.** GoogleTest (core)

**Given** two 20 mm cubes that overlap by 1 mm, two that share a face, and two 0.2 mm apart.

**When** each pair is checked.

**Then** the first gives 400 mm3 within 0.1, the second nothing, and the third a gap of 0.200 mm.
