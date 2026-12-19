---
id: TC-5
title: Open with Enter, rename with a double-click
verifies: [C6]
---

Qt Test, shell.

**Given** a project with Sketch 1 and Sketch 2, the Sketches tab shown, no sketch open.

**When** Sketch 1's name is double-clicked and Esc pressed; then Enter is pressed on Sketch 1's card and the sketch finished; then Edit sketch is chosen in Sketch 2's right-click menu.

**Then** the double-click puts a name field over the name and opens no sketch; Enter opens Sketch 1 for editing; Edit sketch opens Sketch 2.
