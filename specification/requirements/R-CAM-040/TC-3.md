---
id: TC-3
title: A project made before
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** operations with a depth of 4 mm that an older version saved, in blanks that are 0, 2 and 4.5 mm thicker above the part, and a pocket with a typed depth.

**When** the paths are made, and the blank of the pocket gets 5 mm thicker.

**Then** every cut goes 4 mm into the part and shows 4, 6 and 8.5 mm; the pocket stays as deep in the part, and its shown depth grows by 5 mm.
