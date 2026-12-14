---
id: TC-3
title: Delete a shared sketch
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the pattern linked into three parts.

**When** the source is deleted and Cancel is chosen; it is deleted again with Unlink all and delete; then undo is pressed once.

**Then** the question reads "3 parts link to this sketch"; after Cancel nothing has changed; after the second all three parts have the same volume as before and no link; after the undo the source and the three links are back.
