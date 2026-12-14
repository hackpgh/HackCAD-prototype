---
id: TC-4
title: The menu says what kind of step
verifies: [C7]
---

Qt Test, shell.

**Given** an empty project.
**When** a part "Top & bottom" is created, an extrude is added and edited, and the part is renamed to "Base" and deleted.
**Then** the Edit menu offers to undo "Create Top & bottom", "Extrude 1", "Edit Extrude 1", "Rename Base" and "Delete Base" in turn.
