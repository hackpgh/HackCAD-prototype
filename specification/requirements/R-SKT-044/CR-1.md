---
id: R-SKT-044.CR-1
target: R-SKT-044
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): a loop is named by the step it comes from; deleting a part turns links to its sketches into copies; an interface sketch lies on the face of the still part, and two copies of one part cannot have one"
from: 5909a7124d8c
to: cc80a75f1fb1
---

## Clauses

@ C2 edit
~ A-EVAL-1 MUST return the reason as a sentence that names one chain, such as "This would make a loop: Sketch 4 is built from {+Extrude 1 in +}Plate".
@ C5 edit
~ A-UI-1 MUST ask before a sketch with linked instances is deleted, naming the [-number-]{+parts+} [-of-]{+and+} [-parts,-]{+their number,+} and offer Unlink all and delete, and Cancel.
@ C6 edit
~ A-DOC-1 MUST on Unlink all and delete turn every instance into an independent copy and delete the source, as one undo [-step.-]{+step; deleting the part that holds the source MUST turn them into copies too.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,3 +10,3 @@
 
-**When** a step before Extrude 1 in Plate is being edited, and the Sketches panel is opened.
+**When** the history of Plate is rolled back to Sketch 1, before Extrude 1, and the Sketches panel is opened.
 
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** A linked sketch may not depend on the place where it is used. Sketches that would make such a loop are grey for Linked in the Sketches panel, and hovering one says why: "This would make a loop: Sketch 4 is built from Plate". An independent copy is still possible. Moving a step in the history so that a link would loop is refused in the same way.
+**Requirement.** A linked sketch may not depend on the place where it is used. Sketches that would make such a loop are grey for Linked in the Sketches panel, and hovering one says why: "This would make a loop: Sketch 4 is built from Extrude 1 in Plate". An independent copy is still possible. Moving a step in the history so that a link would loop is refused in the same way.
 
-Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. One undo brings everything back.
+Deleting a sketch that others link to asks first: "3 parts link to this sketch". Unlink all and delete turns each instance into an ordinary copy, so no part changes, and then removes the source. What the source's own part has built from the sketch goes with it, and the question names that too. One undo brings everything back.
 
```
