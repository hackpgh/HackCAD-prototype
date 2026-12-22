---
id: TC-M1
title: Limits on the lab PC
verifies: [C1, C2, C3, C4, C5]
---

Manual, on the HackPGH reference PC (8 GB, integrated graphics), before each release.

**Given** the release build, with its built-in scenes of 500,000 and 2,000,000 triangles (R-APP-912 TC-M1), and the S8 project.
**When** `HackCAD --measure-startup` runs five times, `HackCAD --measure-orbit 500000` and `HackCAD --measure-orbit 2000000` once each, and S8 is opened while the system's monitor shows the app's memory.
**Then** the median `first_frame` is at most 3000 ms; at 500,000 triangles `within_16_7_ms` is at least 0.95 (60 fps), and at 2,000,000 the median frame is at most 33.3 ms (30 fps); `full_detail_ms` is at most 500 in both; and memory with S8 open is below 1.5 GB.
