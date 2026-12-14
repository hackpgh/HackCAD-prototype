---
id: TC-1
title: Lit is picked
verifies: [C1, C2, C3]
---

Qt Test, shell.

**Given** a 40 mm box in the isometric view with its edges about 300 px long.
**When** the pointer moves to 200 points on a grid over the box, with a click at each.
**Then** the highlighted item equals the selected one at every point; points within 6 px of an edge give that edge; and each highlight came within 50 ms.
