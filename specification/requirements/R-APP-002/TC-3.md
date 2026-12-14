---
id: TC-3
title: Shortcuts and menu text
verifies: [C6]
---

Qt Test, shell.

**Given** a project where "Extrude 1" and then "Fillet 2" were made.
**When** the Drawing tab is opened and Ctrl+Z (Cmd+Z on macOS) is pressed twice.
**Then** the Edit menu reads "Undo Fillet 2" before the first press and "Undo Extrude 1" after it; after the second, Undo is disabled and Redo reads "Redo Extrude 1".
