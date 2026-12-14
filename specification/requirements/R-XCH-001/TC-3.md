---
id: TC-3
title: Per body or merged
verifies: [C4]
---

GoogleTest, core.

**Given** two 10 mm cubes, 30 mm apart.
**When** they are exported per body and merged.
**Then** there are two files of 12 triangles and one of 24, and the gap between the cubes is 30 mm both within the merged file and between the coordinates in the two files.
