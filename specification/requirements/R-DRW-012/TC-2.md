---
id: TC-2
title: Undo, saving and the edge of the paper
verifies: [C2, C4, C5]
---

Framework: Qt Test.

**Given** a sheet from which the top view was deleted.

**When** a top view is added, dimensioned and set to hide its hidden lines; the project is saved and opened; a view is clicked beside the paper; Alt is held for another.

**Then** the view, its dimension and its setting are there after opening; the click beside the paper adds nothing and the hint bar says why; the one placed with Alt is not lined up; one undo removes one view.
