---
id: R-SKT-047.CR-5
target: R-SKT-047
kind: revision
version: 0.15.0
date: 2026-12-18
issue: "#257"
summary: "SRC-40 (#257): a click where no part is keeps a selected sketch selected and drawn (C8, V1); TC-1 and TC-6 follow; TC-8"
from: 6ba996331dd3
to: e11e83ae4aa8
---

## Clauses

@ meta.source
- [F-SKT-1.C7, F-SKT-1.AC7, F-SKT-1.AC10, SRC-38]
+ [F-SKT-1.C7, F-SKT-1.AC7, F-SKT-1.AC10, SRC-38, SRC-40]
@ C8 replace
- A-UI-1 MUST stop drawing a sketch in place when it leaves the selection, on a click on empty space (where neither a body nor the drawing of C10 is under the pointer), on Esc, on another selection, or when it is opened.
+ A-UI-1 MUST keep a selected sketch selected and drawn in place on a click, plain or with Shift, where no part of a body is under the pointer (on empty space or on the drawing of C10), and stop drawing it only when it leaves the selection: on Esc, on another selection, on Shift+click on its drawing or in the lists, or when it is opened.
@ V1 edit
~ A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch; clicks on its curves, region, label and bare plane keep it selected, a click on empty space [-deselects-]{+keeps it selected, and Esc or a click on the box replaces+} it.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the selection holds Sketch 2, then Sketch 2 and Sketch 3, each drawn in place and marked in both lists, then Sketch 2 alone, then both again, then nothing; then Sketch 2, then nothing; then Sketch 2 opens and is no longer drawn in place. The camera is the same after each click as before it.
+**Then** the selection holds Sketch 2, then Sketch 2 and Sketch 3, each drawn in place and marked in both lists, then Sketch 2 alone, then both again, then nothing; then Sketch 2, which stays selected and drawn after the click on empty space; then Sketch 2 opens and is no longer drawn in place. The camera is the same after each click as before it.
--- a/TC-6.md
+++ b/TC-6.md
@@ -12,3 +12,3 @@
 
-**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour, at once, and the face under it is not lit; on empty space it is 2 px in the accent colour again; after each click on the circle, the fill and the label Sketch 2 is still the one selected and drawn in place; after the click on Sketch 3's bare rectangle Sketch 3 is; the click on the side face in front of Sketch 3's rectangle selects that face, and the click on the hidden line selects something of the box; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves nothing selected and Sketch 3 is no longer drawn. The camera does not move before the sketch is opened.
+**Then** while the pointer rests on the circle its curve is drawn 3 px wide in the hover colour, at once, and the face under it is not lit; on empty space it is 2 px in the accent colour again; after each click on the circle, the fill and the label Sketch 2 is still the one selected and drawn in place; after the click on Sketch 3's bare rectangle Sketch 3 is; the click on the side face in front of Sketch 3's rectangle selects that face, and the click on the hidden line selects something of the box; the Shift-click leaves nothing selected; the double-click opens Sketch 2; the last click leaves Sketch 3 selected and drawn in place (SRC-40). The camera does not move before the sketch is opened.
 
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,15 @@
+---
+id: TC-8
+title: A click where no part is keeps a selected sketch
+verifies: [C8]
+---
+
+Framework: Qt Test.
+
+**Given** a box with Sketch 2 on its side face and Sketch 3 on the Top plane, in the Model workspace, no sketch open.
+
+**When** Sketch 2 is selected in the model tree and a point of the view where nothing is drawn is clicked, then Shift-clicked; Sketch 3 is added in the Sketches tab and the same point is clicked; Esc is pressed; Sketch 2 is selected and the box is clicked, then the empty point; Sketch 2 is selected in the model tree and then Sketch 3.
+
+**Then** after each click on the empty point Sketch 2 is still the one selected, drawn in place with its label; with Sketch 3 added both stay selected and drawn; Esc leaves nothing selected and nothing drawn; the click on the box selects one item of it and Sketch 2 is no longer drawn, and the click on the empty point with no sketch selected leaves nothing selected; the model tree's choice leaves Sketch 3 alone drawn. The camera does not move.
+
+Test: `viewport_sketch_place_test` `emptySpaceKeepsIt`.
--- a/prose.md
+++ b/prose.md
@@ -12,2 +12,4 @@
 
+**A stray click keeps it (#257, SRC-40).** A click on empty space, or on anything that is not a part, used to deselect the sketch and hide it, which the developer found confusing and expected to happen often. A selected sketch now stays until something else is picked, it is Shift-clicked, Esc is pressed or the lists choose otherwise. With no sketch selected, a click on empty space still clears the selection (R-VIEW-003 C4).
+
 **Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.
@@ -21 +23,2 @@
 - TC-7 (Qt Test): The label can be read over the planes, from every side.
+- TC-8 (Qt Test): A click where no part is keeps a selected sketch.
```
