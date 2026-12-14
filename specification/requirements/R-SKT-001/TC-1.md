---
id: TC-1
title: Each constraint type holds after solving
verifies: [C2, C3]
---

Framework: GoogleTest.

**Given** thirteen sketches, one per constraint type, each with geometry 5 mm or 10° away from meeting its rule (for example a line from (0,0) to (50,4) with a horizontal rule; two circles of radius 8 and 11 with an equal rule).

**When** each sketch is solved.

**Then** the status is `solved`, and the rule measured on the result is within 1e-6 mm or 1e-6 rad: the line's end points have equal y, the circles have equal radii, and so on for the other eleven.
