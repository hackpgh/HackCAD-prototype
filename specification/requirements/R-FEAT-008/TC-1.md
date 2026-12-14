---
id: TC-1
title: One step, coarse, no trace
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** a 20-step part at revision 12.

**When** 30 previews of a new extrude with different distances are requested.

**Then** the counter shows 30 evaluations of the new step and none of the others; the revision is still 12, undo has no new entry, and the cache holds no result for the previewed step.
