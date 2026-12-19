---
id: R-SKT-047.CR-7
target: R-SKT-047
kind: correction
version: 0.17.0
date: 2026-12-18
issue: "#256"
summary: "as built (#256): leaving a sketch by Finish sketch, Esc or another workspace selects that sketch alone, marked in both lists and drawn in place; listing the sketches again does not change the selection (C13); TC-10"
from: d70b59acc622
to: 2459839e6636
---

## Clauses

@ C13 insert after C12
+ A-UI-1 MUST, when a sketch is left by Finish sketch, Esc or a switch to another workspace, select that sketch alone, a new one as well as one opened again, so that it is marked in the model tree and the Sketches tab and drawn in place; listing the sketches again MUST NOT change the selection.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,15 @@
+---
+id: TC-10
+title: The sketch just left stays selected
+verifies: [C13]
+---
+
+Framework: Qt Test.
+
+**Given** a box with Sketch 2 on its side face, Sketch 3 on the Top plane and an empty Sketch 4 on the Front plane, in the Model workspace, no sketch open.
+
+**When** Sketch 3 is opened by a double-click in the model tree and finished, then opened from the Sketches tab and finished; opened again and left by Esc; opened again and left for the Drawing workspace and back; then a new sketch is started on the Right plane, a circle drawn and the sketch finished.
+
+**Then** after each leaving the sketch just left, Sketch 3 or the new one, is the only one selected, its row in the model tree and its card in the Sketches tab are selected, Sketch 2's card is not, and it is drawn in place.
+
+Test: `viewport_sketch_place_test` `theEditedSketchStaysSelected`.
--- a/prose.md
+++ b/prose.md
@@ -14,2 +14,4 @@
 
+**Leaving a sketch (#256).** Finishing a sketch used to leave nothing selected, and the Sketches tab, listed again to drop the "(open)" mark, could select whichever card was current, so the first sketch showed up selected instead of the one just edited. Leaving a sketch by Finish sketch, Esc or another workspace now selects that sketch, so the member sees at once where it lies (C13); a sketch left empty is removed as before. Listing the sketches only remembers the current card and never selects it.
+
 **Verification.** A sketch on the side face of a box is selected from the model tree and from the Sketches tab; the drawn rectangle, curves, arrows and label are read from the view, the camera is compared before and after, and the normal arrow is compared with the direction of an extrude of the sketch.
@@ -25 +27,2 @@
 - TC-9 (Qt Test): A box that holds no part keeps a selected sketch.
+- TC-10 (Qt Test): The sketch just left stays selected.
```
