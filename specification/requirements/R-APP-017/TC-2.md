---
id: TC-2
title: Usable and undoable
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the plate from TC-1 showing the coach.
**When** the viewport is orbited, another body is renamed, the first fix is clicked, and Undo is pressed.
**Then** orbiting and renaming work while the card is open; the fix closes the card and the timeline is no longer red; after one Undo the fillet is red at 4 mm again.
