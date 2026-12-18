---
id: TC-4
title: Groups in the panel
verifies: [C6, C7]
---

Qt Test.

**Given** a box with two edges in A and two in B.

**When** the badge of one A edge is dragged onto a B badge; the other A edge is clicked to remove it.

**Then** B has three edges, group A disappears, and B keeps its letter.

Test: `viewport_fillet_test` `badgesMoveEdgesBetweenGroups`, also at 200 %.
