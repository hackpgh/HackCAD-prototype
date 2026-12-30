---
id: TC-1
title: The speed of the part
verifies: [C1, C4]
---

**Runner.** GoogleTest (core)

**Given** a motor part that states 60 rpm on the crank of the 6, 30, 18, 28 mm linkage.

**When** the crank is given a motor, and the crank is set to 90 degrees.

**Then** the speed is 60 rpm, one turn takes 1 s, and the linkage closes at 90 degrees.
