---
id: TC-6
title: A click on the drawn sketch keeps it selected
verifies: [C8, C10, C11, C12]
---

Framework: Qt Test.

**Given** the box of TC-1 with Sketch 2 selected from the model tree and drawn in place, and Sketch 3 on the Top plane, seen from the isometric view.

**When** the pointer rests on Sketch 2's circle, and it is clicked; then on the filled circle, the label, and a point of the plane rectangle beside the box, each clicked; then a point of the rectangle that lies on the box's side face is clicked; then Sketch 2 is selected again and the circle is Shift-clicked; then Sketch 2 is selected again and the circle is double-clicked; then Sketch 3 is selected and a point of the view where nothing is drawn is clicked.

**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour within 50 ms; after each click on the circle, the fill, the label and the bare rectangle Sketch 2 is still the one selected and drawn in place; the click on the rectangle where the box's side face is under it selects that face; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves nothing selected and Sketch 3 is no longer drawn. The camera does not move.
