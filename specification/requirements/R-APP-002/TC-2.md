---
id: TC-2
title: Redo list, groups and saving
verifies: [C3, C4, C5]
---

GoogleTest, core.

**Given** a document with commands A and B, then a group of 30 distance changes sent as one drag.
**When** undo runs once; then the document is written to a file twice, as an autosave and a save would, and redo and undo run once each; then undo runs once more; then command C is committed.
**Then** the first undo reverts all 30 changes, the second reverts B, and after C redo returns "nothing to redo".
