---
id: R-SKT-006.CR-3
target: R-SKT-006
kind: correction
version: 0.19.7
date: 2026-12-19
issue: "#277"
summary: "as built (#277): a step after the sketch that fails neither moves the sketch to the origin nor marks it face lost, when the face is found, settled or the project opened"
from: f733ff45f8e1
to: 43b73717201e
---

## Clauses

@ C3 edit
~ A-DOC-1 MUST keep a sketch whose face can no longer be found, with all its geometry and constraints, at its last known plane and with the status `face [-lost`.-]{+lost`; a step after the sketch that fails MUST NOT give it that status or move it.+}

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A later feature fails
+verifies: [C1, C3]
+---
+
+Framework: GoogleTest.
+
+**Given** the box and sketch of TC-6 with the square extruded twice, and the second extrude moved 500 mm off the box so that it fails.
+
+**When** the sketch's place is asked; the box's height becomes 12 while that extrude still fails; and the project is saved and opened.
+
+**Then** the sketch lies at (50, 30, 10) and then (50, 30, 12), never at the origin, and has neither the status `face lost` nor a last known plane, also after opening.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-If the face no longer exists, the sketch is kept exactly as it was, in its last position, and marked as having lost its face. A banner says so and offers Pick a new face. Choosing one attaches the same drawing there, and one undo takes it back.
+If the face no longer exists, the sketch is kept exactly as it was, in its last position, and marked as having lost its face. A feature after the sketch that fails does not count: the face is still there before it, so the sketch stays on it and is not marked. A banner says so and offers Pick a new face. Choosing one attaches the same drawing there, and one undo takes it back.
 If the same face comes back, by an undo or because a formula gives the body a size again, the sketch lies on it again without being asked. It is never put on another face in its place: only the member chooses a new one.
@@ -15 +15,2 @@
 - TC-6 (GoogleTest): A later feature on the face.
+- TC-7 (GoogleTest): A later feature fails.
```
