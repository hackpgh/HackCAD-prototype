---
id: TC-3
title: Failed and deleted parts
verifies: [C6]
---

Qt Test.

**Given** a sheet of a part,
**when** a fillet is made too large so that the rebuild fails, then undone, then the part is deleted,
**then** the views keep their lines each time, with a message while the part is failing and "The part was deleted" at the end, and the window accepts clicks throughout.
