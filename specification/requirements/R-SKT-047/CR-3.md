---
id: R-SKT-047.CR-3
target: R-SKT-047
kind: correction
version: 0.14.1
date: 2026-12-18
issue: "#240"
summary: "as built (#240): the bare rectangle yields to anything of a body the view would pick, a face or an edge or vertex within 6 px (C10); TC-6 clicks Sketch 3's rectangle beside and behind the box, as Sketch 2's lies wholly on its face"
from: 909ae596ee6b
to: 44a3a4042039
---

## Clauses

@ C10 edit
~ A-REND-1 MUST find under the pointer the drawing of a selected sketch: its curves within 6 px, its filled regions and its label anywhere, and its plane rectangle only where no {+face of a body, and no edge or vertex of a +}body [-face-]{+within 6 px,+} is under the pointer; a body face that hides them, as in C5, is found first.

## Files

```diff
--- a/TC-6.md
+++ b/TC-6.md
@@ -8,6 +8,8 @@
 
-**Given** the box of TC-1 with Sketch 2 selected from the model tree and drawn in place, and Sketch 3 on the Top plane, seen from the isometric view.
+**Given** the box of TC-1, from in front of Sketch 2's side face, a little from above and beside it, with Sketch 2 selected from the model tree and drawn in place, and Sketch 3, the line across the box on the Top plane.
 
-**When** the pointer rests on Sketch 2's circle, and it is clicked; then on the filled circle, the label, and a point of the plane rectangle beside the box, each clicked; then a point of the rectangle that lies on the box's side face is clicked; then Sketch 2 is selected again and the circle is Shift-clicked; then Sketch 2 is selected again and the circle is double-clicked; then Sketch 3 is selected and a point of the view where nothing is drawn is clicked.
+**When** the pointer rests on Sketch 2's circle, and then on empty space; the circle is clicked, then the filled circle, then the label; then Sketch 3 is selected and a point of its plane rectangle beside the box is clicked, then a point of the side face behind which Sketch 3's rectangle lies; then Sketch 3 is selected again and its line is clicked where the box hides it; then Sketch 2 is selected again and the circle is Shift-clicked; then Sketch 2 is selected again and the circle is double-clicked; then Sketch 3 is selected and a point of the view where nothing is drawn is clicked.
 
-**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour within 50 ms; after each click on the circle, the fill, the label and the bare rectangle Sketch 2 is still the one selected and drawn in place; the click on the rectangle where the box's side face is under it selects that face; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves nothing selected and Sketch 3 is no longer drawn. The camera does not move.
+**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour, at once, and the face under it is not lit; on empty space it is 2 px in the accent colour again; after each click on the circle, the fill and the label Sketch 2 is still the one selected and drawn in place; after the click on Sketch 3's bare rectangle Sketch 3 is; the click on the side face in front of Sketch 3's rectangle selects that face, and the click on the hidden line selects something of the box; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves nothing selected and Sketch 3 is no longer drawn. The camera does not move before the sketch is opened.
+
+Test: `viewport_sketch_place_test` `clickTheDrawing`.
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,3 @@
 
-**Picking the drawn sketch (#240).** The drawing answers the pointer like the things of the model: a click on its curves, its filled regions or its label keeps the sketch selected, Shift+click takes it out, a double-click opens it, and hovering draws its curves thicker in the hover colour. The bare plane rectangle takes the pointer only where no body is under it, and a body face in front of the sketch is found first, so the model can still be picked around and in front of a selected sketch. Only a click where nothing is, neither a body nor the drawing, is a click on empty space (C8).
+**Picking the drawn sketch (#240).** The drawing answers the pointer like the things of the model: a click on its curves, its filled regions or its label keeps the sketch selected, Shift+click takes it out, a double-click opens it, and hovering draws its curves thicker in the hover colour. The bare plane rectangle takes the pointer only where nothing of a body is under it (a face, or an edge or vertex within 6 px, as the view would pick it), and a body face in front of the sketch is found first, so the model can still be picked around and in front of a selected sketch. Only a click where nothing is, neither a body nor the drawing, is a click on empty space (C8).
 
```
