---
id: TC-3
title: Shortcuts and menu text
verifies: [C6]
---

Qt Test, shell.

**Given** the window of a project where part "Box", "Extrude 1" and then "Extrude 2" were made.
**When** Ctrl+Z (Cmd+Z on macOS) is pressed three times, and then Shift+Ctrl+Z three times.
**Then** the Edit menu reads "Undo Extrude 2" before the first press and "Undo Extrude 1" after it; after the third, Undo is disabled and Redo reads "Redo Create Box"; at the end Undo reads "Undo Extrude 2" and Redo is disabled.

Then the tab Drawing is opened, and undo and redo are pressed once more: they do the same there.
