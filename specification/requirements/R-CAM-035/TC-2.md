---
id: TC-2
title: Night-light copper
verifies: [C1, C2, C5]
---

**Runner.** GoogleTest (core)

**Given** the board's copper from the board itself, as SVG and as DXF.

**When** isolation is made from each.

**Then** the three paths are equal within 0.01 mm, every net is separated, and no trace is narrower by more than 0.02 mm.
