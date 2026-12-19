---
id: R-SKT-047.CR-6
target: R-SKT-047
kind: correction
version: 0.15.1
date: 2026-12-18
issue: "#251"
summary: "as built (#251): a box drag that encloses or crosses no part of a body keeps a selected sketch, within its drawing or beside it; a box that holds parts selects them (C8); TC-9"
from: e11e83ae4aa8
to: d70b59acc622
---

## Clauses

@ C8 edit
~ A-UI-1 MUST keep a selected sketch selected and drawn in place on a click, plain or with Shift, where no part of a body is under the pointer (on empty space or on the drawing of C10), and {+on a box drag that encloses or crosses no part of a body, wherever the box lies, and +}stop drawing it only when it leaves the selection: on Esc, on another selection, on Shift+click on its drawing or in the lists, or when it is opened.

## Files

```diff
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,15 @@
+---
+id: TC-9
+title: A box that holds no part keeps a selected sketch
+verifies: [C8]
+---
+
+Framework: Qt Test.
+
+**Given** a box with Sketch 2 on its side face and Sketch 3 on the Top plane, in the Model workspace, no sketch open, Sketch 2 selected in the model tree.
+
+**When** a box is dragged within Sketch 2's label, then on empty space from right to left, then on empty space from left to right; then a box is dragged over the whole view; then, with no sketch selected, a box is dragged on empty space.
+
+**Then** after each of the first three boxes Sketch 2 is still the one selected and drawn in place; the box over the whole view selects the parts it encloses and Sketch 2 is no longer selected or drawn; the last box leaves nothing selected.
+
+Test: `viewport_sketch_place_test` `aBoxKeepsIt`.
--- a/prose.md
+++ b/prose.md
@@ -12,3 +12,3 @@
 
-**A stray click keeps it (#257, SRC-40).** A click on empty space, or on anything that is not a part, used to deselect the sketch and hide it, which the developer found confusing and expected to happen often. A selected sketch now stays until something else is picked, it is Shift-clicked, Esc is pressed or the lists choose otherwise. With no sketch selected, a click on empty space still clears the selection (R-VIEW-003 C4).
+**A stray click keeps it (#257, SRC-40).** A click on empty space, or on anything that is not a part, used to deselect the sketch and hide it, which the developer found confusing and expected to happen often. A selected sketch now stays until something else is picked, it is Shift-clicked, Esc is pressed or the lists choose otherwise. With no sketch selected, a click on empty space still clears the selection (R-VIEW-003 C4). A box drag follows the same rule (#251): one that encloses or, from right to left, crosses no part of a body keeps the sketch, wherever it lies, within the sketch's drawing or beside it; one that holds parts selects them, as any other pick does, and so does a box from right to left over the label that crosses a face behind it.
 
@@ -24 +24,2 @@
 - TC-8 (Qt Test): A click where no part is keeps a selected sketch.
+- TC-9 (Qt Test): A box that holds no part keeps a selected sketch.
```
