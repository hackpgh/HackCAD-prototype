---
id: R-SKT-006.CR-4
target: R-SKT-006
kind: correction
version: pending
date: 2027-01-02
issue: "#428"
summary: "as built (#428): a sketch on a face, its projected edges and its references follow when a step before the one the face is named after changes"
from: 43b73717201e
to: 22b21a49ba34
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: An earlier step moves the face
+verifies: [C1, C3, C6]
+---
+
+Framework: GoogleTest, `attach_earlier`.
+
+**Given** a block of 100 × 60 × 10 mm, extruded from a sketch whose sizes are rules, and a second sketch on its side at x = 100; the same with a cut between the two, and with the second sketch on a body of another part that lies on that side itself or is made from its projected edges.
+
+**When** only the first sketch, or only the cut, gets another size, also while the timeline is rolled back to before the extrude; that is undone and redone; the size leaves no body and then leaves one again; and the project is saved and opened.
+
+**Then** the second sketch lies each time on the middle of the face as it is now, with a width of 140 mm at (140, 30, 5), and what is kept about the face is what the body shows; without a body it has the status `face lost` and stays where the face was last; and it lies on the face again when the body is back.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin. The face is taken as it was when the sketch was drawn: a later feature that joins material to that face or cuts into it does not move the sketch, nor what was built from it.
+**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin. The face is taken as it was when the sketch was drawn: a later feature that joins material to that face or cuts into it does not move the sketch, nor what was built from it. It makes no difference which earlier step moves the face: the one the face belongs to, the sketch that one was made from, a cut between them, or a step of another part.
 
@@ -16 +16,2 @@
 - TC-7 (GoogleTest): A later feature fails.
+- TC-8 (GoogleTest): An earlier step moves the face.
```
