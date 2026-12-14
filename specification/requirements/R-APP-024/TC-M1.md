---
id: TC-M1
title: Limits on the lab PC
verifies: [C1, C2, C3, C4, C5]
---

Manual, on the HackPGH reference PC (8 GB, integrated graphics), before each release.

**Given** the release build and the benchmark models.
**When** the benchmark is run with its on-screen counter.
**Then** start-up is at most 3.0 s as a median of five; 500,000 triangles run at 60 fps and 2,000,000 at 30 fps or more for a 10 s orbit; full detail is back within 500 ms; and memory with S8 open is below 1.5 GB.
