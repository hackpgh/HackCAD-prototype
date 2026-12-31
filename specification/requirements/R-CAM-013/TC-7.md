---
id: TC-7
title: Random holes
verifies: [C3, C7, C9, C10]
---

**Runner.** GoogleTest (core)

**Given** 72 random parts with holes and countersinks, and for each of them bits of random kinds, widths and cutting lengths, with random depths.

**When** every operation is made.

**Then** each has a reason why there is no path, or a path that stays within the cutting length and the depth below the blank, never moves fast through material, only goes straight down with a bit that cuts downwards, and leaves the part whole.
