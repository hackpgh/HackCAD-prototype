---
id: R-SKT-010.CR-1
target: R-SKT-010
kind: revision
version: 0.8.12
date: 2026-12-15
issue: "#15"
summary: "as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver"
from: 40d19fc23530
to: 129aea5f85f1
---

## Clauses

@ C6 edit
~ A-UI-1 MUST add no automatic constraint to a shape drawn while Alt is held, except the joins inside the shape [-itself.-]{+itself and between the lines of a chain.+}
@ C8 insert after C7
+ A-SOLV-1 MUST propose to lock a new point at the origin when it is within 8 screen pixels of it and of no other point.
@ C9 insert after C8
+ A-SOLV-1 MUST propose an on curve constraint for a new circle or three-point arc drawn through an existing point.
@ C10 insert after C9
+ A-SOLV-1 MAY move existing geometry to add a proposed constraint only when the constraint cannot be met otherwise, and by no more than twice the sum of the distances that C1 and C2 allow.
@ C11 insert after C10
+ A-UI-1 MUST make the 8 screen pixels grow with the interface scale.
@ C12 insert after C11
+ A-SOLV-1 MUST keep the end of a shape with a typed size where that size puts it, also when a point is near the pointer.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: A typed size comes first
+verifies: [C12]
+---
+
+Framework: GoogleTest, `SketchSuggest.a_typed_size_is_not_pulled_to_a_point`.
+
+**Given** a line that ends at (40, 0).
+
+**When** a line is drawn from (0, 30) towards that end, with a typed length of 49.8 mm.
+
+**Then** it is 49.8 mm long, has that dimension, and is not joined to the first line.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The origin
+verifies: [C8]
+---
+
+Framework: GoogleTest, `SketchSuggest.the_origin_takes_a_point_that_no_other_point_does`.
+
+**Given** an empty sketch at a scale of 10 pixels per mm.
+
+**When** a line is drawn from (0.3, -0.2) to (20, 30), and another one to (0.3, 0.1).
+
+**Then** the first line starts at (0, 0) with a lock, and the second is joined to it with a coincident constraint.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Through a point
+verifies: [C9]
+---
+
+Framework: GoogleTest, `SketchSuggest.circles_and_arcs_go_through_points`.
+
+**Given** a point at (30, 0) at a scale of 10 pixels per mm.
+
+**When** a circle is drawn through (29.5, 0.2) and a three-point arc by way of (29.6, 0.1).
+
+**Then** each gets one on curve constraint with the point.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: The last side of an outline
+verifies: [C1, C10]
+---
+
+Framework: GoogleTest, `SketchSuggest.the_last_side_closes_the_outline`.
+
+**Given** three joined lines drawn nearly level, upright and level, at a scale of 10 pixels per mm.
+
+**When** the fourth is drawn back to the start, where its ends are less than 1 mm out of line.
+
+**Then** it is joined at both ends and vertical, and the outline has 4 free motions.
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: The reach at 200 %
+verifies: [C11]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** a line from (30, 10), at interface scales of 100 % and 200 %.
+
+**When** another line ends 12 pixels beside that point.
+
+**Then** it is joined to it at 200 %, and not at 100 %, where it ends at the pointer.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 - A point within 8 pixels of another point joins it. Failing that, it takes the middle of a line, or lies on a curve.
+- A point near the origin is locked there, unless another point is already near.
+- A circle or an arc drawn through a point stays on it.
 - An arc that continues a line becomes tangent to it.
@@ -7,3 +9,5 @@
 
-Each rule's mark shows faintly during the drawing. Holding Alt turns all this off, except for the joins that hold the new shape together. A rule that is already implied, or that would clash, is never added. The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".
+Each rule's mark shows faintly during the drawing. Holding Alt turns all this off, except for the joins that hold the new shape and a chain of lines together. A rule that is already implied, or that would clash, is never added. What was there before stays where it is, unless the rule needs it to give way a little, such as when the last side of a hand-drawn outline closes it. At an interface scale of 200 % the 8 pixels are 16.
+
+The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".
 
@@ -18 +22,6 @@
 - TC-5 (GoogleTest): Nothing redundant.
+- TC-6 (GoogleTest): The origin.
+- TC-7 (GoogleTest): Through a point.
+- TC-8 (GoogleTest): The last side of an outline.
+- TC-9 (Qt Test): The reach at 200 %.
+- TC-10 (GoogleTest): A typed size comes first.
```
