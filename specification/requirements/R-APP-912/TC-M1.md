---
id: TC-M1
title: Frame rate on the floor machine
verifies: [C1]
---

**Given** the shop PC with 8 GB of memory and integrated graphics, and the built-in 500,000-triangle test scene in a 1920 × 1080 window.
**When** `HackCAD --measure-orbit` runs for 10 s.
**Then** at least 95% of frames take 16.7 ms or less.
