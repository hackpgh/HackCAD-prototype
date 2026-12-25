---
id: TC-1
title: Clicks on the model select nothing
verifies: [C1, C2, C4, C5]
---

Framework: Qt Test.

**Given** two boxes, a face of the first selected, and a sketch with a rectangle opened on that face, no tool on.

**When** the pointer rests on, and then clicks, double-clicks and Shift+clicks the sketch's face, a face, an edge and a corner of the second box; a box is dragged round the rectangle and the second box; Delete is pressed after a click on each.

**Then** the model's selection is empty from the opening of the sketch on; nothing of the model is drawn in the hover colour; the click clears the selection of the sketch; the box drag selects the four lines of the rectangle and nothing else; Delete after a click removes nothing; both boxes are as they were.
