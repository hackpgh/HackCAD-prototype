---
id: R-SKT-009.CR-1
target: R-SKT-009
kind: revision
version: 0.8.12
date: 2026-12-15
issue: "#15"
summary: "as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver"
from: 48344ae74c95
to: 4446990ca75d
---

## Clauses

@ C7 insert after C6
+ A-DOC-1 MUST keep an ellipse whose second axis was drawn or typed longer than its first, with the longer one as its long axis.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The second axis is longer
+verifies: [C7]
+---
+
+Framework: GoogleTest, `SketchShapes.an_ellipse_by_its_full_axes`.
+
+**Given** an empty sketch.
+
+**When** an ellipse is drawn with its first axis 15 mm and its second 25 mm from the centre.
+
+**Then** its long axis stands upright, its short half axis is 15 mm, and its sizes are still given in the order drawn: 30 and 50.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A slot is drawn by clicking its two centres and then setting its width. It is two straight sides and two round ends around a centre line, and its length (overall) and width are dimensioned automatically. A polygon is drawn from its centre to a corner, with 3 to 64 sides (6 to begin with; the range and the starting number are assumed). Its sides always stay equal. An ellipse is drawn from its centre by dragging out the long axis and then the short one, and each axis can be typed as its full length.
+**Requirement.** A slot is drawn by clicking its two centres and then setting its width. It is two straight sides and two round ends around a centre line, and its length (overall) and width are dimensioned automatically. A polygon is drawn from its centre to a corner, with 3 to 64 sides (6 to begin with; the range and the starting number are assumed). Its sides always stay equal. An ellipse is drawn from its centre by dragging out the long axis and then the short one, and each axis can be typed as its full length. If the second axis comes out longer, it is the long one; nothing is refused for that.
 
@@ -12 +12,2 @@
 - TC-4 (Qt Test): Values out of range.
+- TC-5 (GoogleTest): The second axis is longer.
```
