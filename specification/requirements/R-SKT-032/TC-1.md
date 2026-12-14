---
id: TC-1
title: Tiers and extension lines
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** a 240 × 105 outline at 2 px per mm, with widths of 60, 120 and 240 below it and one gap of 10 mm.

**When** the layout is computed.

**Then** the dimension lines are 28, 50 and 72 px from the outline in that order, each extension line starts 3 px from its point and ends 6 px past its line, and the 10 mm gap has its arrows outside.
