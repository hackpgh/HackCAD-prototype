---
id: R-SKT-012.CR-1
target: R-SKT-012
kind: revision
version: 0.9.3
date: 2026-12-15
issue: "#16"
summary: "as built (#16): closing and adding tangents to splines, sizes that go to the corner of a fillet, what a trim leaves, IDs never used again, one undo step for each change, points on the mirror line, and how the five tools are used"
from: 325ab035b7dd
to: 5a63a446432d
---

## Clauses

@ C1 edit
~ A-UI-1 MUST draw a spline through the clicked [-points and-]{+points,+} end it on a double-click or [-Enter.-]{+Enter, and close it on a click on its first point once it has three.+}
@ C8 insert after C7
+ A-SOLV-1 MUST add a tangent constraint by itself where a spline joins the end of a line or arc within 3° of its direction.
@ C9 insert after C8
+ A-DOC-1 MUST let the sizes and constraints that a filleted line or arc had at its corner go on to the construction point, keep the others that still hold, and report how many were removed.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A length goes to the corner
+verifies: [C9]
+---
+
+Framework: GoogleTest, `sketch_fillet.a_length_goes_to_the_corner`.
+
+**Given** a 100 × 60 rectangle whose lower side has a length of 100 and whose right side a height of 60.
+
+**When** both lower corners get a fillet, of 8 and of 10.
+
+**Then** the length is a distance of 100 between the two construction points, the height is still 60, and the straight part of the lower side is 82 long.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A closed spline
+verifies: [C1]
+---
+
+Framework: Qt Test, `viewport_edit_test aClosedSpline`.
+
+**Given** the Spline tool and four clicks.
+
+**When** the first point is clicked again.
+
+**Then** the spline is closed and its area is shaded.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** A spline is a smooth curve through the points that are clicked; a double-click or Enter ends it. It passes exactly through each point, has no sudden change in curvature, and can be made tangent to a line at its end. Its points can be dimensioned like any others, and points can be added or removed.
+**Requirement.** A spline is a smooth curve through the points that are clicked; a double-click or Enter ends it. A click on the first point closes it. It passes exactly through each point, has no sudden change in curvature, and can be made tangent to a line at its end. Its points can be dimensioned like any others, and points can be added or removed. Where it joins a line or arc in almost the same direction, it becomes tangent by itself.
 
-Fillet rounds one corner where two lines or arcs meet, with a typed radius that becomes a dimension. The original corner stays as a construction point, so a size measured to the corner keeps its meaning. If the radius is too big, the largest one that fits is shown and nothing is made.
+Fillet rounds one corner where two lines or arcs meet, with a typed radius that becomes a dimension. The original corner stays as a construction point, so a size measured to the corner keeps its meaning: the length of a side becomes the distance to that point. If the radius is too big, the largest one that fits is shown and nothing is made.
 
@@ -13 +13,3 @@
 - TC-5 (Qt Test): Too large.
+- TC-6 (GoogleTest): A length goes to the corner.
+- TC-7 (Qt Test): A closed spline.
```
