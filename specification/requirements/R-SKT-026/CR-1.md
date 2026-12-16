---
id: R-SKT-026.CR-1
target: R-SKT-026
kind: correction
version: 0.10.9
date: 2026-12-16
issue: "#20"
summary: "as built (#20): projected edges, their links and what happens when a source is lost"
from: ed731de1cf59
to: b22564d5af47
---

## Clauses

@ C2 edit
~ A-KERN-1 MUST keep the kind of curve where the projection allows it: a line gives a line, a circle parallel to the plane gives a circle, [-and -]a tilted circle gives an [-ellipse.-]{+ellipse, an edge seen from its end gives a point, and any other curve gives a spline through 17 points of it.+}
@ C9 insert after C8
+ A-DOC-1 MUST leave out of a picked face the edges that fall on geometry that is projected already.

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: An upright side, a pipe and a post
+verifies: [C2, C9]
+---
+
+Framework: GoogleTest. In `projection.points_and_whole_faces` and `projection.other_forms`.
+
+**Given** a box, seen from above, and a pipe that a bar runs through.
+
+**When** an upright edge of the box, then all edges of one upright side, then the curve where bar and pipe meet are projected.
+
+**Then** the upright edge is a point, the side adds one line and no second point, and the curve is a fixed spline.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** Project copies edges into the sketch from any body in the project: a single edge, or all the edges of a face. They arrive at their true position, seen square to the sketch. Lines stay lines and circles stay circles; a tilted circle becomes an ellipse.
+**Requirement.** Project copies edges into the sketch from any body in the project: a single edge, or all the edges of a face. They arrive at their true position, seen square to the sketch. Lines stay lines and circles stay circles; a tilted circle becomes an ellipse. Any other curve, such as a part of a tilted circle, becomes a spline through 17 points, which is close and not exact. An edge that is seen from its end becomes a point.
 
-Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.
+Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Of a face, edges that lie above each other come once. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.
 
@@ -14 +14,2 @@
 - TC-6 (GoogleTest): A tilted circle.
+- TC-7 (GoogleTest): An upright side, a pipe and a post.
```
