---
id: TC-1
title: Save state and selection
verifies: [C1, C2, C3]
---

Qt Test, shell.

**Given** a new 3D print project "cube" with a 40 × 40 × 10 mm extrude.
**When** Ctrl/Cmd+S is pressed and the suggested name accepted; the distance is changed to 12; Undo is pressed; the top face is clicked; then two bodies are selected.
**Then** the dialog suggests `cube.hackcad`; the state reads "Saved", "Unsaved changes", then "Saved"; the units read "mm · 0.01"; the summary reads "1 face · 1,600 mm²" and then "2 bodies".
