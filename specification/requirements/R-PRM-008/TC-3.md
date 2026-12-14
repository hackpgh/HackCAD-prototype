---
id: TC-3
title: Hover and go
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** wall is used by Sketch 1's width and by Extrude 2's distance.

**When** the width label is hovered for 500 ms, and the entry in the list is clicked.

**Then** the list reads "Extrude 2 distance"; Extrude 2 is selected and its distance field is visible.
