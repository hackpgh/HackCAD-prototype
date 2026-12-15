---
id: R-SKT-005.CR-1
target: R-SKT-005
kind: correction
version: 0.8.11
date: 2026-12-15
issue: "#14"
summary: "as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick"
from: dcc65cf95bc7
to: a2899abcaf31
---

## Clauses

@ C8 insert after C7
+ A-DOC-1 MUST refuse to attach a sketch to a face that has no persistent name, say why, and leave the project unchanged.
@ C9 insert after C8
+ A-KERN-1 MUST give a sketch on the Top, Front and Right planes the normals +Z, -Y and +X, and the X axes +X, +X and +Y.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A face without a name
+verifies: [C8]
+---
+
+Framework: GoogleTest.
+
+**Given** a part with one box.
+
+**When** a sketch is attached to a fifth side of the box, to a face given by its number, and to a face of a feature that does not exist.
+
+**Then** each is refused with the message that this cannot carry a sketch, and the part still has one feature.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: The axes of the origin planes
+verifies: [C9]
+---
+
+Framework: GoogleTest.
+
+**Given** an empty part.
+
+**When** a sketch is attached to the Top, the Front and the Right plane.
+
+**Then** the normals are (0,0,1), (0,-1,0) and (1,0,0), and the X axes are (1,0,0), (1,0,0) and (0,1,0).
--- a/prose.md
+++ b/prose.md
@@ -5,2 +5,5 @@
 The attachment is stored as a reference to the face, not as a position.
+A face that the project cannot name yet is refused, with the reason. An attachment by position would lie on the wrong face after the next change.
+
+On the three origin planes the sketch is seen from the same side as in the view of that name: Top from above with X to the right, Front from the front with X to the right, Right from the right with Y to the right.
 
@@ -15 +18,3 @@
 - TC-5 (GoogleTest): Datum and origin planes.
+- TC-6 (GoogleTest): A face without a name.
+- TC-7 (GoogleTest): The axes of the origin planes.
```
