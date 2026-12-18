---
id: TC-3
title: Flip and switch
verifies: [C3, C4]
---

Qt Test.

**Given** a loop of four top edges of a box, bevelled with 2 on the top and 4 on the sides.

**When** Flip side is clicked; then Fillet is chosen and Chamfer again.

**Then** on all four sides the 4 mm are on the top; after switching twice the same edges and values are there.

Tests: `fillet_test` `chamfer.flip_side_swaps_the_faces_on_every_edge` (the faces, by the area of the top), and `viewport_fillet_test` `switchingKeepsTheEdges` (the panel, by Flip side and the keys F and C), also at 200 %.
