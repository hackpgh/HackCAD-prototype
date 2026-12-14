---
id: TC-2
title: Only the picked faces, names kept
verifies: [C4, C5]
---

GoogleTest.

**Given** the block with a fillet on a top edge made after the draft, and a horizontal face among the picked ones.

**When** one side gets 2°; then the horizontal face is added.

**Then** the other faces are unchanged and the fillet is built with its reference found; the second is refused, naming the horizontal face.
