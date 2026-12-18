---
id: R-SKT-047.CR-1
target: R-SKT-047
kind: correction
version: 0.12.2
date: 2026-12-18
issue: "#229"
summary: "as built (#229): Shift+click adds or takes out a sketch in either list, marked in both; at most two selected sketches are drawn (11 of the view's 24 layers each); the label is centred under the lowest corner and names the face in the core's words, such as Side 1"
from: f10852adb213
to: 063809174885
---

## Clauses

@ C1 edit
~ A-UI-1 MUST select a sketch outside sketch mode on a click on its row in the model tree or on its card in the Sketches tab, add a sketch to the selection on Shift+click, {+or take it out again, in either list, +}and keep it in the one selection of the [-document.-]{+document, marked in both lists.+}
@ C2 edit
~ A-REND-1 MUST draw each selected sketch, while no sketch is open, with its plane as a rectangle along the sketch's own axes, in the plane colour filled at 12 % opacity with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side, or the size of the origin planes about its origin for a sketch with no [-shapes.-]{+shapes; as many sketches as the view's 24 layers leave room for, at most two (11 layers each).+}
@ C6 edit
~ A-UI-1 MUST label the rectangle, [-beside-]{+centred under+} its corner nearest the bottom of the [-view,-]{+view (above it where there is no room),+} with the sketch's name and what it lies on, {+the face named in the core's words, +}such as{+ "Sketch 2 · on Side 1 of Extrude 1",+} "Sketch 2 · on Top face of Extrude 1" or "Sketch 1 · on Front plane".

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,4 +10,4 @@
 
-**When** Sketch 2's row in the model tree is clicked, then Sketch 3's card in the Sketches tab is Shift-clicked, then Esc is pressed; then Sketch 2 is clicked and empty space is clicked; then Sketch 2 is clicked and double-clicked.
+**When** Sketch 2's row in the model tree is clicked, then Sketch 3's card in the Sketches tab is Shift-clicked, Shift-clicked again and once more, then Esc is pressed; then Sketch 2 is clicked and empty space is clicked; then Sketch 2 is clicked and double-clicked.
 
-**Then** the selection holds Sketch 2, then Sketch 2 and Sketch 3, each drawn in place, then nothing; then Sketch 2, then nothing; then Sketch 2 opens and is no longer drawn in place. The camera is the same after each click as before it.
+**Then** the selection holds Sketch 2, then Sketch 2 and Sketch 3, each drawn in place and marked in both lists, then Sketch 2 alone, then both again, then nothing; then Sketch 2, then nothing; then Sketch 2 opens and is no longer drawn in place. The camera is the same after each click as before it.
--- a/TC-5.md
+++ b/TC-5.md
@@ -12,2 +12,2 @@
 
-**Then** Sketch 2's label names it and its face as the model tree names that face, such as "Sketch 2 · on Right face of Extrude 1", beside the rectangle's corner nearest the bottom of the view; Sketch 5 is drawn where its face was, labelled "Sketch 5 · lost its face".
+**Then** Sketch 2's label names it and its face in the core's words for that face, such as "Sketch 2 · on Side 1 of Extrude 1", centred under the rectangle's corner nearest the bottom of the view; Sketch 5 is drawn where its face was, labelled "Sketch 5 · lost its face".
--- a/prose.md
+++ b/prose.md
@@ -5,2 +5,4 @@
 **Notes for the builder.** The selection holds items of bodies only; a sketch has to become an item of the selection, so the tree, the Sketches tab and the view agree (R-VIEW-003 C7).
+
+**As built (#229).** A sketch in the selection is an item of kind body with the sketch's ID, as the model tree made it already; the view keeps it through a rebuild. The drawing is a layer of the view (`SketchInPlace`), not part of the scene: the plane, the fills, the curves and the three arrows are drawn depth-tested, and the same lines again in dashes at half strength over everything, so where nothing hides them the dashes lie on the solid lines. Each sketch takes 11 of the renderer's 24 layers, so at most two selected sketches are drawn at a time. The face in the label is named in the core's words (`naming::words`), such as "Side 1" or "Top face"; the model tree does not name faces. Sketches still cannot be picked in the view.
 
```
