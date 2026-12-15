---
id: R-SKT-013.CR-1
target: R-SKT-013
kind: revision
version: 0.9.3
date: 2026-12-15
issue: "#16"
summary: "as built (#16): closing and adding tangents to splines, sizes that go to the corner of a fillet, what a trim leaves, IDs never used again, one undo step for each change, points on the mirror line, and how the five tools are used"
from: 89a5131ad441
to: 0878389243bd
---

## Clauses

@ C8 insert after C7
+ A-DOC-1 MUST split a line or arc whose middle is trimmed into two pieces on the same curve, make an arc of a trimmed circle, and remove a curve that nothing crosses as a whole.
@ C9 insert after C8
+ A-DOC-1 MUST NOT give the ID of a removed entity or constraint to another one, also after saving, opening, undoing and redoing.
@ C10 insert after C9
+ A-DOC-1 MUST make each fillet, offset and mirror, and each drag of Trim, one undo step, and refuse one after which the sketch has no solution, with the reason.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: What a trim leaves
+verifies: [C8]
+---
+
+Framework: GoogleTest, `sketch_trim.the_middle_leaves_two_pieces_on_one_line` and `circles_become_arcs_and_whole_shapes_go`.
+
+**Given** a horizontal line crossed by two others and joined to a third at its end, a circle crossed by a line, and a line that nothing crosses.
+
+**When** the middle of the first line, the upper half of the circle and the last line are trimmed.
+
+**Then** two pieces on one line are left, the second joined to what the line was joined to; the lower half of the circle is an arc with the same radius dimension; the last line is gone.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: IDs are not used again
+verifies: [C9]
+---
+
+Framework: GoogleTest, `sketch_ids.*`.
+
+**Given** a sketch whose highest entity was removed, as it is and after it was saved and opened, and a sketch from a file written before.
+
+**When** another shape is drawn.
+
+**Then** the shape gets a higher number than the removed one; the old file opens, and nothing is added to it until something is removed.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: One drag, one step
+verifies: [C10]
+---
+
+Framework: Qt Test, `viewport_edit_test aDragTrimsManyPieces`.
+
+**Given** a line crossed by several others.
+
+**When** the mouse drags across several pieces with T held, and then one undo is made.
+
+**Then** the pieces are gone after the drag, and all are back after the undo.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,5 @@
 
-Trim removes the pieces of curves that the pointer passes over, each up to the nearest crossings, while T is held or the tool is on. With Shift it extends a curve to the next one instead. Rules that no longer make sense are removed, and the hint bar says how many.
+Trim removes the pieces of curves that the pointer passes over, each up to the nearest crossings, while T is held or the tool is on. With Shift it extends a curve to the next one instead. A line whose middle goes stays as two pieces, and a circle becomes an arc. Rules that no longer make sense are removed, and the hint bar says how many.
+
+The number of what was removed is never used again, because the names of regions are made of these numbers. The sketch keeps the highest number it has given out, as soon as that says more than the entities that are left. Files written before this open as they are.
 
@@ -13 +15,4 @@
 - TC-5 (Qt Test): Rules after a trim.
+- TC-6 (GoogleTest): What a trim leaves.
+- TC-7 (GoogleTest): IDs are not used again.
+- TC-8 (Qt Test): One drag, one step.
```
