---
id: TC-2
title: Nothing is lost
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** a project with two bodies, one face selected, unsaved changes and a rotated view.
**When** Extrude is started with an uncommitted distance of 5 mm, Ctrl/Cmd+4 and then Ctrl/Cmd+1 are pressed, and then Undo is pressed.
**Then** no extrude was added; the same face is selected; the view is the same; each switch took at most 200 ms; and Undo reverts the last change made before.
