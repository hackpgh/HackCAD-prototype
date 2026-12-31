---
id: TC-1
title: Free distance
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** Medium and the ratios 3 : 1, 2.5 : 1, 7 : 3 and 3.14159 : 1.

**When** pairs are made.

**Then** they have 20 and 60, 20 and 50, and 21 and 49 teeth, at 40, 35 and 35 mm; the last has 21 and 66 teeth, the smallest pair whose ratio is within 0.005 of it, and says 3.143 : 1 instead of 3.142 : 1.
