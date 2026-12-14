---
id: TC-1
title: A cam
verifies: [C1, C7]
---

**Runner.** GoogleTest (core)

**Given** base radius 15 mm, lift 8 mm, rise 120, dwell 60, fall 120 and dwell 60 degrees.

**When** it is made and turned once.

**Then** the follower is 8.000 mm up from 120 to 180 degrees, 4.000 mm at 60, and 0 from 300 to 360, and one undo removes cam, follower and joints.
