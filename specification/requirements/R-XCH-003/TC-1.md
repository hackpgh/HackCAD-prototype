---
id: TC-1
title: Three bodies, three files
verifies: [C1, C3, C5]
---

Qt Test, shell.

**Given** the saved project `pocket-arcade` with the bodies "Front", "Back", "Lid/A", a second "Back", and a reference body "Pi".
**When** Ctrl/Cmd+E is pressed with nothing selected and "Export" is clicked; then with only "Front" and "Pi" selected.
**Then** the first gives `pocket-arcade-Front.stl`, `pocket-arcade-Back.stl`, `pocket-arcade-Back-2.stl` and `pocket-arcade-Lid-A.stl` beside the project; the second lists one body.
