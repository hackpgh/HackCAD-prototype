---
id: TC-3
title: Events name what changed; previews leave no trace
verifies: [C4, C5]
---

GoogleTest, core.

**Given** a document with part "Box" and no pending events.
**When** the extrude distance is previewed at 15, 16 and 17 mm, the part is selected, and then a command sets the distance to 17 mm.
**Then** the log grows by exactly 1, and the events after the command list the extrude feature as changed and nothing as added or removed.
