---
id: TC-M1
title: Start time on the floor machine
verifies: [C1, C3]
---

**Given** a shop PC with 8 GB of memory and integrated graphics, restarted and left idle for two minutes, with the release build installed.
**When** `HackCAD --measure-startup` runs five times and `hackcad_bench` once.
**Then** the median `first_frame` is under 3000 ms, and the three benchmark medians are within 16, 100 and 1000 ms.
