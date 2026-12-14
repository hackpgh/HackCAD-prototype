---
id: TC-2
title: Closing with changes
verifies: [C4]
---

Qt Test, shell.

**Given** a project with unsaved changes and a file layer that refuses to write.
**When** the window is closed and "Cancel" is chosen; then closed again and "Save" chosen; then, with writing allowed, closed and "Don't save" chosen.
**Then** the project stays open after the first two, the second with a message naming the reason; it closes after the third and the file is unchanged.
