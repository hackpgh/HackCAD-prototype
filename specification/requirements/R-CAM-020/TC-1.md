---
id: TC-1
title: Gouge
verifies: [C1, C8]
---

**Runner.** GoogleTest (core)

**Given** a 6 mm deep pocket in a part, with a path that goes to 7 mm. (HackCAD refuses to plan a pocket that is deeper than drawn, so the test lowers the finished path.)

**When** it is simulated.

**Then** one gouge of 1.0 mm within 0.1 is reported, with the operation and the place; at 6 mm there is none.
