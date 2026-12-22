---
id: TC-M1
title: Start time on the floor machine
verifies: [C1, C3]
---

**Given** a shop PC with 8 GB of memory and integrated graphics, restarted and left idle for two minutes, with the release build installed, and an optimised build of the tests.
**When** `HackCAD --measure-startup` runs five times, and the benchmark programs `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark` of the test build once each.
**Then** the median `first_frame` is under 3000 ms, and the medians of `sketch_drag_200`, `preview_extrude_200` and `rebuild_50` are within 16, 100 and 1000 ms.
