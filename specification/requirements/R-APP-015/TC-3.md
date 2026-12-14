---
id: TC-3
title: Templates and dropped files
verifies: [C4, C5, C6]
---

Qt Test, shell.

**Given** the start screen with Woodworking selected.
**When** "Box" is clicked with the name "crate" and inches; the project is changed and closed without saving; "Box" is clicked again; then a file is dropped on the start screen.
**Then** "crate" opens unsaved in inches; the second one has the original size; "Box", "Enclosure", "Bracket" and "Bookshelf" are offered; and the dropped project opens.
