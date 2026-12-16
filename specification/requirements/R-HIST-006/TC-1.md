---
id: TC-1
title: Not built in part
verifies: [C1, C3]
---

GoogleTest `resolver.builds_no_part_of_a_fillet`.

**Given** a plate with one fillet step on all four vertical edges.

**When** line-3 is deleted and the outline is closed as a triangle, so that two of the edges no longer exist and nothing reaches the limit for a likely match.

**Then** the fillet is failed with code lost_reference, no edge is rounded in the new result, and the two missing edges are described with their faces and "Extrude 1".
