---
id: R-SKT-047.CR-2
target: R-SKT-047
kind: revision
version: 0.13.0
date: 2026-12-18
issue: 240
summary: "SRC-38 (#240): a click on the drawn sketch keeps it selected (C10-C12, C8 empty space), TC-6"
from: 063809174885
to: 909ae596ee6b
---

## Clauses

@ meta.source
- [F-SKT-1.C7, F-SKT-1.AC7]
+ [F-SKT-1.C7, F-SKT-1.AC7, F-SKT-1.AC10, SRC-38]
@ meta.design
- [SCR-MODEL-01.E7, SCR-MODEL-01.S5, SCR-MODEL-01.I4]
+ [SCR-MODEL-01.E7, SCR-MODEL-01.S5, SCR-MODEL-01.I4, SCR-MODEL-01.I5]
@ C8 edit
~ A-UI-1 MUST stop drawing a sketch in place when it leaves the selection, on a click on empty [-space,-]{+space (where neither a body nor the drawing of C10 is under the pointer),+} on Esc, on another selection, or when it is opened.
@ C10 insert after C9
+ A-REND-1 MUST find under the pointer the drawing of a selected sketch: its curves within 6 px, its filled regions and its label anywhere, and its plane rectangle only where no body face is under the pointer; a body face that hides them, as in C5, is found first.
@ C11 insert after C10
+ A-UI-1 MUST, on a click on the drawing of C10, select that sketch alone and keep it drawn in place, take it out of the selection on Shift+click, and open it on a double-click.
@ C12 insert after C11
+ A-UI-1 MUST draw the curves of a sketch whose drawing (C10) is under the pointer 3 px wide in the hover colour, within 50 ms of the pointer stopping.
@ V1 edit
~ A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the [-sketch.-]{+sketch; clicks on its curves, region, label and bare plane keep it selected, a click on empty space deselects it.+}

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A click on the drawn sketch keeps it selected
+verifies: [C8, C10, C11, C12]
+---
+
+Framework: Qt Test.
+
+**Given** the box of TC-1 with Sketch 2 selected from the model tree and drawn in place, and Sketch 3 on the Top plane, seen from the isometric view.
+
+**When** the pointer rests on Sketch 2's circle, and it is clicked; then on the filled circle, the label, and a point of the plane rectangle beside the box, each clicked; then a point of the rectangle that lies on the box's side face is clicked; then Sketch 2 is selected again and the circle is Shift-clicked; then Sketch 2 is selected again and the circle is double-clicked; then Sketch 3 is selected and a point of the view where nothing is drawn is clicked.
+
+**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour within 50 ms; after each click on the circle, the fill, the label and the bare rectangle Sketch 2 is still the one selected and drawn in place; the click on the rectangle where the box's side face is under it selects that face; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves nothing selected and Sketch 3 is no longer drawn. The camera does not move.
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,5 @@
 
-**As built (#229).** A sketch in the selection is an item of kind body with the sketch's ID, as the model tree made it already; the view keeps it through a rebuild. The drawing is a layer of the view (`SketchInPlace`), not part of the scene: the plane, the fills, the curves and the three arrows are drawn depth-tested, and the same lines again in dashes at half strength over everything, so where nothing hides them the dashes lie on the solid lines. Each sketch takes 11 of the renderer's 24 layers, so at most two selected sketches are drawn at a time. The face in the label is named in the core's words (`naming::words`), such as "Side 1" or "Top face"; the model tree does not name faces. Sketches still cannot be picked in the view.
+**As built (#229).** A sketch in the selection is an item of kind body with the sketch's ID, as the model tree made it already; the view keeps it through a rebuild. The drawing is a layer of the view (`SketchInPlace`), not part of the scene: the plane, the fills, the curves and the three arrows are drawn depth-tested, and the same lines again in dashes at half strength over everything, so where nothing hides them the dashes lie on the solid lines. Each sketch takes 11 of the renderer's 24 layers, so at most two selected sketches are drawn at a time. The face in the label is named in the core's words (`naming::words`), such as "Side 1" or "Top face"; the model tree does not name faces. Sketches still cannot be picked in the view; a click on one fell through to the empty space behind and deselected it, reported as a bug in SRC-38 (#240).
+
+**Picking the drawn sketch (#240).** The drawing answers the pointer like the things of the model: a click on its curves, its filled regions or its label keeps the sketch selected, Shift+click takes it out, a double-click opens it, and hovering draws its curves thicker in the hover colour. The bare plane rectangle takes the pointer only where no body is under it, and a body face in front of the sketch is found first, so the model can still be picked around and in front of a selected sketch. Only a click where nothing is, neither a body nor the drawing, is a click on empty space (C8).
 
@@ -15 +17,2 @@
 - TC-5 (Qt Test): The label, also for a lost face.
+- TC-6 (Qt Test): A click on the drawn sketch keeps it selected.
```
