---
id: TC-2
title: Only the sketch stays
verifies: [C3, C4, C8]
---

Framework: Qt Test.

**Given** Sketch 2, opened on the Top plane after the extrude of TC-1, open with a rectangle, one projected edge of the body, the Line tool on and one line beside the body selected.

**When** the button is clicked, the pointer rests over where the body was, and then Finish sketch is clicked.

**Then** the view holds no body and hovering there highlights nothing; the grid, the rectangle, the projected edge and the marks are drawn; the camera, the Line tool and the selection are as before; after Finish sketch the body is drawn in the Model workspace.
