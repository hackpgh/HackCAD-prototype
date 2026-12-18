---
id: TC-6
title: A click on the drawn sketch keeps it selected
verifies: [C8, C10, C11, C12]
---

Framework: Qt Test.

**Given** the box of TC-1, from in front of Sketch 2's side face, a little from above and beside it, with Sketch 2 selected from the model tree and drawn in place, and Sketch 3, the line across the box on the Top plane.

**When** the pointer rests on Sketch 2's circle, and then on empty space; the circle is clicked, then the filled circle, then the label; then Sketch 3 is selected and a point of its plane rectangle beside the box is clicked, then a point of the side face behind which Sketch 3's rectangle lies; then Sketch 3 is selected again and its line is clicked where the box hides it; then Sketch 2 is selected again and the circle is Shift-clicked; then Sketch 2 is selected again and the circle is double-clicked; then Sketch 3 is selected and a point of the view where nothing is drawn is clicked.

**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour, at once, and the face under it is not lit; on empty space it is 2 px in the accent colour again; after each click on the circle, the fill and the label Sketch 2 is still the one selected and drawn in place; after the click on Sketch 3's bare rectangle Sketch 3 is; the click on the side face in front of Sketch 3's rectangle selects that face, and the click on the hidden line selects something of the box; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves nothing selected and Sketch 3 is no longer drawn. The camera does not move before the sketch is opened.

Test: `viewport_sketch_place_test` `clickTheDrawing`.
