---
id: R-SKT-048.CR-1
target: R-SKT-048
kind: correction
version: 0.12.1
date: 2026-12-17
issue: "#230"
summary: "as built (#230): C6, S10 and the TC Givens as built — Pick a new source and picking a new face for a lost face also show the bodies; Sketch 1 is a rectangle on the Top plane that the extrude uses, the projecting tests use Sketch 2 drawn after it; E13 off has no frame or fill under the pointer"
from: 3ab39230195e
to: 1d17f063c4ea
---

## Clauses

@ C6 edit
~ A-REND-1 MUST show the bodies while the Project [-tool-]{+tool, From part, Pick a new source+} or [-From-]{+the+} [-part-]{+picking of a new face for a lost face+} is active, and leave them out again when it ends while the toggle is off.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** Sketch 1 open on the top face of a 100 × 60 × 20 mm extrude, at 100 % and at 200 % interface scale.
+**Given** Sketch 1, a 100 × 60 mm rectangle on the Top plane that an extrude of 20 mm uses, open, at 100 % and at 200 % interface scale.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** Sketch 1 of TC-1 open with a rectangle, one projected edge, the Line tool on and one line selected.
+**Given** Sketch 2, opened on the Top plane after the extrude of TC-1, open with a rectangle, one projected edge of the body, the Line tool on and one line beside the body selected.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** Sketch 1 of TC-1, which an extrude of 20 mm uses, open with the bodies hidden.
+**Given** Sketch 1 of TC-1 open with the bodies hidden.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,6 +8,6 @@
 
-**Given** Sketch 1 of TC-1 open with the bodies hidden.
+**Given** Sketch 2 of TC-2 open with the bodies hidden.
 
-**When** Project is started, an edge of the body is clicked, and Esc ends the tool.
+**When** Project is started, an edge of the body is clicked, and Esc ends the tool; then From part is started and Esc ends it.
 
-**Then** the bodies show while Project is on and the edge can be picked; after Esc they are left out again and the button is still off.
+**Then** the bodies show while Project is on and the edge can be picked; after Esc they are left out again and the button is still off; From part shows them in the same way.
--- a/TC-5.md
+++ b/TC-5.md
@@ -10,4 +10,4 @@
 
-**When** Ana opens the second sketch, and another project; Ben opens the first sketch; the project file is compared with the one before.
+**When** Ben opens the second sketch; Ana opens it, finishes it and opens it again, and opens a sketch of another project; the project file is compared with the one before.
 
-**Then** Ana's sketches open with the bodies hidden, in both projects; Ben's opens with the bodies shown; the project file holds nothing of the choice.
+**Then** Ana's sketches open with the bodies hidden, in both projects; Ben's opens with the bodies shown; the bodies show between Ana's sketches; the choice changes nothing in the project, and the project file holds nothing of it.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** While a sketch is open, a small button at the right end of the hint bar hides the solid model and shows it again. With the bodies hidden only the sketch is on screen: its grid, its projected edges and its marks. Nothing else changes: the camera, the tool and the selection stay, and the model is still rebuilt after every change, so it is current when it comes back. Project and From part need the bodies to pick from, so they show them while they are on. The choice is the member's, like the mark filter: it holds for every sketch and project, starts with the bodies shown, and never goes into the project file. Outside a sketch the bodies are always shown.
+**Requirement.** While a sketch is open, a small button at the right end of the hint bar (24 × 24 px at 100 %) hides the solid model and shows it again. With the bodies hidden only the sketch is on screen: its grid, its projected edges and its marks. Nothing else changes: the camera, the tool and the selection stay, and the model is still rebuilt after every change, so it is current when it comes back. Project and From part need the bodies to pick from, so they show them while they are on; so do Pick a new source and picking a new face for a lost face. The choice is the member's, like the mark filter: it holds for every sketch and project, starts with the bodies shown, and never goes into the project file. Outside a sketch the bodies are always shown.
 
```
