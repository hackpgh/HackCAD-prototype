---
id: TC-2
title: Night-light copper
verifies: [C1, C2, C5]
---

**Runner.** GoogleTest (core)

**Given** the night light as a board of the project, and its copper as SVG and as DXF, each in millimetres and in inches.

**When** isolation is made from each.

**Then** the paths of all five are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
