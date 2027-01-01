---
id: TC-1
title: Night light
verifies: [C1, C4, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** the night-light board, with 0.9 and 1.0 mm drills and a 1/16 in end mill owned, in 1.6 mm stock.

**When** the job is made.

**Then** there are four operations: isolation, 12 holes of 0.9 mm, 30 of 1.0 mm, and the outline; the holes end at -2.1 mm.
