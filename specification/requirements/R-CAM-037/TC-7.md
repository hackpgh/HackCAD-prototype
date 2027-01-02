---
id: TC-7
title: The probing file
verifies: [C3, C16, C17, C18]
---

**Runner.** GoogleTest (core)

**Given** a probe block with G38.2, blocks with G38.3, two probing moves, another depth or a spindle start, and a machine whose setup is not finished.

**When** the height map is started on each.

**Then** only the first gives a file, it reads back with all points, a damaged one is found, a point without contact stops the program, and the others say why the points are measured by hand.
