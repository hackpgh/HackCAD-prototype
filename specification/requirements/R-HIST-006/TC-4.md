---
id: TC-4
title: Delete a step that others use
verifies: [C7]
---

GoogleTest `repair.the_step_under_a_sketch_is_deleted`, for a sketch on the deleted step. Naming the users before the deletion follows with the command in the timeline.

**Given** Extrude 1, Extrude 2 (joined block), Fillet 3 on an edge of the block, Hole 4 in Extrude 1.

**When** deletion of Extrude 2 is requested and confirmed, then undone.

**Then** the request names Fillet 3 only. After it, Fillet 3 is failed and Hole 4 is not built. After the undo all steps are built.
