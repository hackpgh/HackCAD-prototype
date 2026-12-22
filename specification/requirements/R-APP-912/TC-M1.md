---
id: TC-M1
title: Frame rate on the floor machine
verifies: [C1]
---

**Given** the shop PC with 8 GB of memory and integrated graphics, and the built-in scene of 50 balls of 10,000 triangles, 500,000 in all, in a 1920 × 1080 window.
**When** `HackCAD --measure-orbit` runs: the camera turns 0.6° each frame for 10 s, then stands still, and the app prints JSON with `frames`, `median_ms`, `p95_ms`, `within_16_7_ms`, `on_refresh` (the part of the frames that missed no refresh of the display), `full_detail_ms`, `refresh_hz` and the graphics device, and exits with 0. `HackCAD --measure-orbit 2000000` does the same with 200 balls.
**Then** `within_16_7_ms` is at least 0.95.
