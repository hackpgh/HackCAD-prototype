---
id: TC-8
title: A plane moves below a reference
verifies: [C4, C6]
---

Framework: GoogleTest, `attach_earlier.a_shown_sketch_follows_the_plane`.

**Given** a block with a cut; a sketch on its top that shows a sketch on the plane of the project, and a sketch on the plane of the project that shows a sketch on the block's top.

**When** only the cut gets another size, so that the middle of the top moves.

**Then** both references have the coordinates that they get in a new sketch at the same place.
