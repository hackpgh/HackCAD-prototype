---
id: TC-3
title: Random faces
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** 24 random parts with a wall along one side, blanks of random size, and flat bits of random widths and cutting lengths.

**When** the top is faced.

**Then** each operation has a reason why there is no path, or a path that stays off the wall and above the face, within the cutting length, and comes into the material from beside the blank.
