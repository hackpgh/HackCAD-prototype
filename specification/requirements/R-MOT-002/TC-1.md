---
id: TC-1
title: N20 motor
verifies: [C1, C4]
---

**Runner.** GoogleTest (core)

**Given** a 60 rpm N20 motor on the crank of the 6, 30, 18, 28 mm linkage.

**When** Drive ▸ Motor joint is chosen, and the crank is set to 90 degrees.

**Then** the speed is 60 rpm, one turn takes 1 s, and the linkage closes at 90 degrees.
