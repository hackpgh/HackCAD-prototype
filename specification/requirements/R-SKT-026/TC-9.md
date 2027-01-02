---
id: TC-9
title: The plane moves, the source does not
verifies: [C1, C4]
---

Framework: GoogleTest, `attach_earlier.projected_edges_follow_the_plane`.

**Given** a sketch on the side of a block, with an edge of a post in another part projected into it.

**When** the sketch that the block was extruded from gets another size, so that the side and its middle move; that is undone and redone; and the size is changed again while the timeline is rolled back to before the block.

**Then** the projected edge has each time the coordinates that the same edge gets in a new sketch on that side.
