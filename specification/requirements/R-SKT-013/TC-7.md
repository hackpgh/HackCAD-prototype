---
id: TC-7
title: IDs are not used again
verifies: [C9]
---

Framework: GoogleTest, `sketch_ids.*`.

**Given** a sketch whose highest entity was removed, as it is and after it was saved and opened, and a sketch from a file written before.

**When** another shape is drawn.

**Then** the shape gets a higher number than the removed one; the old file opens, and nothing is added to it until something is removed.
