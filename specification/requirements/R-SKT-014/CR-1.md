---
id: R-SKT-014.CR-1
target: R-SKT-014
kind: revision
version: 0.9.3
date: 2026-12-15
issue: "#16"
summary: "as built (#16): closing and adding tangents to splines, sizes that go to the corner of a fillet, what a trim leaves, IDs never used again, one undo step for each change, points on the mirror line, and how the five tools are used"
from: 5c490a43448e
to: 91201a022756
---

## Clauses

@ C9 insert after C8
+ A-SOLV-1 MUST use a point that lies on the mirror line for both sides, and leave out what is its own mirror image.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Half an outline
+verifies: [C9]
+---
+
+Framework: GoogleTest, `sketch_mirror.half_an_outline` and `what_it_refuses`.
+
+**Given** three sides of a 20 × 30 rectangle that begin and end on a construction line, and a circle whose centre is on that line.
+
+**When** the three sides are mirrored, and then the circle.
+
+**Then** there is one closed region of 1200 mm², and the circle is refused because it is its own mirror image.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A circular pattern spreads its copies evenly over the given angle, a full circle to start with.
+**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. What ends on the line is used by both sides, so half an outline and its image close. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A circular pattern spreads its copies evenly over the given angle, a full circle to start with.
 
@@ -13 +13,2 @@
 - TC-5 (GoogleTest): Break one link.
+- TC-6 (GoogleTest): Half an outline.
```
