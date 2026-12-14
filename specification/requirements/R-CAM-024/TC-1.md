---
id: TC-1
title: Shape of a file
verifies: [C1, C2, C3, C10, C11, C12, C13]
---

**Runner.** GoogleTest (core)

**Given** the router table job on a mm profile, run with the computer's language set to German.

**When** it is posted.

**Then** G21, G90, G17, G94 and the work offset come before the first movement, 9.525 is written as 9.525, there is no comma or exponent in a number, the first cut has a feed after a spindle start and a wait of 3 s or more, and the file ends with the safe height, M5 and the end of program.
