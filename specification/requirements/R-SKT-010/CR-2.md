---
id: R-SKT-010.CR-2
target: R-SKT-010
kind: revision
version: pending
date: 2026-12-30
issue: "#424"
summary: "as built (#424): a sketch on a face catches the corners of the body, and seven rough edges of the tutorials"
from: 129aea5f85f1
to: 2482070ac993
---

## Clauses

@ C13 insert after C12
+ A-SOLV-1 MUST also propose the rules of C2 to the straight, round and elliptic edges that bound the flat face the sketch lies on, as the body stood before the sketch, prefer the sketch's own geometry where both are equally good, and add each edge that is used as projected construction geometry (R-SKT-026).

## Files

```diff
--- /dev/null
+++ b/TC-11.md
@@ -0,0 +1,13 @@
+---
+id: TC-11
+title: The corners of the body
+verifies: [C13]
+---
+
+Framework: GoogleTest, `sketch_on_body.a_point_goes_exactly_to_the_body`, and Qt Test, `viewport_sketch_test`.
+
+**Given** a sketch on the top face of a 40 by 20 mm box with a round hole.
+
+**When** lines are drawn that end within reach of a corner, of the middle of an edge, of the centre of the hole and of an edge.
+
+**Then** each end is exactly there, and the edges used are in the sketch as projected construction geometry.
--- /dev/null
+++ b/TC-12.md
@@ -0,0 +1,13 @@
+---
+id: TC-12
+title: Only what is meant
+verifies: [C13, C6]
+---
+
+Framework: GoogleTest, `sketch_on_body.catches_only_what_is_meant` and `sketch_on_body.a_face_with_many_holes_stays_quick`.
+
+**Given** the same sketch, and one on a face with a hundred holes.
+
+**When** a line is drawn with Alt held, one out of reach of the edges, and one near a point of the sketch and a corner of the body.
+
+**Then** the first two catch nothing and add no edge, the third joins the point of the sketch, and a move of the pointer over the many holes stays quick.
--- /dev/null
+++ b/TC-13.md
@@ -0,0 +1,13 @@
+---
+id: TC-13
+title: The body changes, and no ledge
+verifies: [C13]
+---
+
+Framework: GoogleTest, `sketch_on_body.follows_the_body`, `follows_an_earlier_cut` and `leaves_no_ledge`.
+
+**Given** a rectangle drawn from a corner of the box, once 1e-6 mm beside it.
+
+**When** the rectangle is cut out of the box, and the box is then made larger, or an earlier step moves the corner.
+
+**Then** the cut has no face narrower than the drawing, the body can be meshed, and the rectangle follows the corner.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,3 @@
 - A point within 8 pixels of another point joins it. Failing that, it takes the middle of a line, or lies on a curve.
+- On a sketch that lies on a face of a body, a point also joins the corners of that face, the middles of its edges, the centres of its round edges and holes, or lies on an edge.
 - A point near the origin is locked there, unless another point is already near.
@@ -12,2 +13,4 @@
 The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".
+
+**The body stays linked (C13).** A point that was caught at a corner is exactly on it, not nearly, so no ledge is left beside it. The edge comes into the sketch as a projected construction line, with a rule that ties the point to it. When the body changes, the point follows, as with an edge that was projected by hand; Break link ends that. An edge that nothing in the sketch uses is not kept. Only the edges of the sketch's own face count, and what was drawn in the sketch wins over them, so a crowded sketch gets few surprises. Faces that are not flat, edges of other forms, and dragging a finished point do not catch the body.
 
@@ -27 +30,4 @@
 - TC-10 (GoogleTest): A typed size comes first.
+- TC-11 (GoogleTest and Qt Test): The corners of the body.
+- TC-12 (GoogleTest): Only what is meant.
+- TC-13 (GoogleTest): The body changes, and no ledge.
```
