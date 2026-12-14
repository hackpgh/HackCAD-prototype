---
id: TC-3
title: Chain and inside corners
verifies: [C4, C5]
---

GoogleTest.

**Given** a 200 × 190 × 10 mm plate with a 6 mm wide rim and a cross rib, both 12 mm high; and a rounded rectangle block.

**When** Inside corners is used on the plate; one top edge of the block is picked with and without Tangent chain; then one sharp corner of the block's sketch is rounded.

**Then** all rib and rim root edges and inside vertical edges are in group A and no outside edge; the block gives its whole loop, or one edge; after the change the loop includes the new arc.
