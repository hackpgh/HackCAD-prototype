---
id: TC-1
title: Only changed pictures are drawn
verifies: [C4, C6]
---

GoogleTest with the off-screen renderer.

**Given** a seven-step part with all pictures drawn.

**When** step 4 (a shell) changes its wall from 2 to 1.5 mm, which leaves the bounding box as it is.

**Then** exactly four pictures are drawn (steps 4 to 7), and the old ones are returned as pending until then.
