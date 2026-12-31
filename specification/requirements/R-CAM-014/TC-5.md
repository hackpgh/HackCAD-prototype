---
id: TC-5
title: Random shapes
verifies: [C2, C3, C4, C5, C9]
---

**Runner.** GoogleTest (core)

**Given** 24 random parts, each with a sunk shape of random corners and depth, and V-bits of random angles, tips, widths and cutting lengths.

**When** the shape is V-carved and engraved.

**Then** each operation has a reason why there is no path, or a path that is nowhere wider or deeper than the drawing, stays within the cutting length and never moves fast through material.
