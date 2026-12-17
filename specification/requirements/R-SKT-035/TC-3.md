---
id: TC-3
title: One size per group
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** groups A (r_corner = 12 mm) and B (r_grip = 30 mm).

**When** the panel and the viewport are read.

**Then** A is blue and B green, each with its letter; there is one "r_corner = R12 mm" and one "= A" tag, one "r_grip = R30 mm" and one "= B" tag; the top left button reads "Top left corner, group A, 12 mm".
