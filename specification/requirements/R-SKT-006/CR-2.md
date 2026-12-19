---
id: R-SKT-006.CR-2
target: R-SKT-006
kind: correction
version: 0.19.6
date: 2026-12-19
issue: "#276"
summary: "as built (#276): the sketch plane is found on its face as the body stood before the sketch, in the place shown and in every feature built from it; a later feature on that face moves neither"
from: ece6aed716a2
to: f733ff45f8e1
---

## Clauses

@ C1 replace
- A-EVAL-1 MUST recompute the sketch plane from its face on every rebuild, before the sketch's own features are built.
+ A-EVAL-1 MUST recompute the sketch plane on every rebuild from its face as the body stood before the sketch, before the sketch's own features are built, so that the sketch and every feature built from it lie where the sketch was drawn whatever a later step does to that face.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A later feature on the face
+verifies: [C1]
+---
+
+Framework: GoogleTest.
+
+**Given** a box 100 × 60 × 10 with a sketch on its top face holding a 10 × 10 square at sketch position (20, 10), and the square extruded 10 mm and joined to the box.
+
+**When** the same square is extruded again, 15 mm and joined, after the first.
+
+**Then** the sketch origin stays (50, 30, 10), the centre of the top face as it was drawn, after either feature, and the box gains 1000 mm³ and then 1500 mm³: the second solid stands where the first one does.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin.
+**Requirement.** Whenever the model rebuilds, the sketch's plane is worked out again from its face, and the drawing moves with it. Inside the sketch nothing changes: every shape keeps its place relative to the sketch's origin. The face is taken as it was when the sketch was drawn: a later feature that joins material to that face or cuts into it does not move the sketch, nor what was built from it.
 
@@ -14 +14,2 @@
 - TC-5 (GoogleTest): Another face is never taken.
+- TC-6 (GoogleTest): A later feature on the face.
```
