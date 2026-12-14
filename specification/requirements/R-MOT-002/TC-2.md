---
id: TC-2
title: Refusals
verifies: [C2, C3, C5]
---

**Runner.** GoogleTest (core)

**Given** the 3 : 1 gear pair with a driven pinion.

**When** a speed of NaN, a speed of -60, and a drive on the large gear are set.

**Then** the first is refused, the second turns the other way, and the third is refused, naming the pinion's drive.
