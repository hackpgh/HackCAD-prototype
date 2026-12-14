---
id: TC-1
title: Drag and type are equal
verifies: [C1, C3, C4]
---

Qt Test.

**Given** a 40 mm square region on the top of a block.

**When** the arrow is dragged to 12.3 mm at a zoom with 0.5 mm steps; the value is replaced by 12.3 and then by "1/2 in".

**Then** after the drag all three places show 12.5; then 12.3; then 12.7 mm; each time the ghost has that height.
