---
id: TC-2
title: Following the board
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the job of TC-1 with 4 passes set by hand and a clean simulation.

**When** a trace is moved by 1 mm, and a 1.0 mm hole is added.

**Then** isolation and the 1.0 mm drilling are made again with 31 holes, 4 passes are kept, 0.9 mm drilling is not recalculated, and the simulation is out of date.
