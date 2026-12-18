---
id: TC-1
title: A size that is there is offered to change
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a sketch with a line of length 105 (driving) and a circle of diameter 30 (driving), and the Dimension tool on.

**When** the line is clicked and the mouse is moved beside it, then the click is made; then Esc, and the circle is clicked and the mouse moved, and the click is made.

**Then** no ghost shows; the 105 label is lit; the hint bar reads "Line 1 already has a size, 105. Click to change it"; the click opens the value field on the 105 label and the sketch has the same number of dimensions as before. The same for the circle with "Circle 1 already has a size, Ø30". Picking the line with the mouse above its bounding box (its horizontal extent, another kind) shows a ghost as before.
