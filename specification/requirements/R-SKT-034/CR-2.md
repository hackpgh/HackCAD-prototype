---
id: R-SKT-034.CR-2
target: R-SKT-034
kind: correction
version: pending
date: 2027-01-02
issue: "#455"
summary: "as built (#455): every corner keeps its arc or chamfer under the same IDs while a size changes, the dimensions of the shape stay, and a body that loses its outline because corners are larger than fits says so; TC-6 to TC-8 added"
from: 8bfe82adb730
to: 45304611f70f
---

## Clauses

@ C10 insert after C9
+ A-SOLV-1 MUST leave each corner its arc, or its chamfer line and construction arc, under the same IDs, and the shape its dimensions, while a size of the shape or of a group changes and the finish of the corner stays.
@ C11 insert after C10
+ A-DOC-1 MUST say "Its corners are larger than fits: make them smaller, or the sketch larger." in the reason of a step that no longer finds its region, when a group of that sketch has the largest size that fits in place of its own.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A body follows a parameter
+verifies: [C10]
+---
+
+Framework: GoogleTest.
+
+**Given** a 100 × 60 rectangle whose width and height are parameters, all corners at 8, once Round and once Chamfer, and 10 mm extruded from it.
+
+**When** the width is set to 140 and the height to 45, both are undone and done again, and the project is saved, opened and its width set to 80.
+
+**Then** at each step the corners have the same arcs, lines and construction arcs, the region has the same name, and the volume of the body is that of the outline within 0.001 mm³.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: No room for the corners, and room again
+verifies: [C10, C11]
+---
+
+Framework: GoogleTest.
+
+**Given** the same plate with all corners at 20, once Round and once Chamfer.
+
+**When** the height is set to 30 and back to 60, and both are undone.
+
+**Then** at 30 the corners have 15, and the body says that the corners are larger than fits; at 60 and after undo the body has its first volume again.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: Any size, and a hole on a corner
+verifies: [C10]
+---
+
+Framework: GoogleTest.
+
+**Given** the plate with corners at 8; and the same with a circle concentric with one rounded corner.
+
+**When** the width goes through 300, 17, 1000, 20, 101, 100, 99 and 40; and with the circle through 140, 60 and 100.
+
+**Then** no rule of the sketch is lost, the volume follows each width, and the circle stays on the centre of the corner.
--- a/prose.md
+++ b/prose.md
@@ -5,2 +5,4 @@
 The shape's width and height do not change when its corners do. In the rule list a group is one line: "Corners A (top) equal · R = r_corner", or "· chamfer = 2" for a chamfer; the arcs, tangents and equal rules that hold its corners are not listed apart. A group is kept as one radius dimension and equal rules from its first corner to the others; a chamfer is measured as the radius of a construction arc about its corner point, so that it too has a radius to be equal to. Each change is one undo step.
+
+When the width, the height or the size of a group changes, by typing or by a parameter, every corner keeps its own arc or chamfer. A body that was made from the outline finds it again and follows. When the corners then need a whole side, the outline has one side less and the body cannot follow; its reason says that the corners are larger than fits. The body comes back when there is room again.
 
@@ -15 +17,4 @@
 - TC-5 (GoogleTest): Undo.
+- TC-6 (GoogleTest): A body follows a parameter.
+- TC-7 (GoogleTest): No room for the corners, and room again.
+- TC-8 (GoogleTest): Any size, and a hole on a corner.
```
