---
id: R-HIST-004.CR-1
target: R-HIST-004
kind: revision
version: 0.10.14
date: 2026-12-16
issue: "#28"
summary: "as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time"
from: 7597cfadcd91
to: 2a70546b440d
---

## Clauses

@ C3 edit
~ A-NAME-1 MUST NOT use a kernel index, a memory address, an iteration order or a coordinate in a [-name.-]{+name; only the number of C8 follows the places of the elements.+}
@ C8 edit
~ A-NAME-1 MUST give elements whose names are still equal after C5 and C6 a number {+in the order of their places, rounded to 0.0001 mm, +}and the mark weak.
@ C12 insert after C11
+ A-NAME-1 MUST replace the list of names inside a name by a checksum of it when the list is longer than 256 characters.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `names.of_a_simple_part`.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `names.survive_edits_renames_and_reordering`.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `names.of_a_divided_face` and `names.of_merged_faces`.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `names.of_copies`.
 
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-GoogleTest, repeated for every registered step type.
+GoogleTest `names.every_step_names_every_face`, repeated for every registered step type.
 
--- a/TC-6.md
+++ b/TC-6.md
@@ -6,3 +6,3 @@
 
-GoogleTest on macOS, Linux and Windows.
+GoogleTest `names.stored_ones_follow_a_new_rule`, and `corpus.the_names_of_the_bin_are_the_golden_ones` on macOS, Linux and Windows.
 
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,5 @@
 
-An edge is named by the faces on both sides of it, and a corner by the faces that meet there. A face that is only trimmed, extended or moved keeps its name. When a cut divides a face, all pieces keep the name and are told apart by their neighbours. When two faces become one, the result answers to both names. Copies made by a pattern or a mirror carry the copying step and the position in front of the original name. If two elements still have the same name, they get a number and are marked weak; a weak name is never trusted by itself (R-HIST-005).
+An edge is named by the faces on both sides of it, and a corner by the faces that meet there. A face that is only trimmed, extended or moved keeps its name. When a cut divides a face, all pieces keep the name and are told apart by their neighbours. When two faces become one, the result answers to both names. Copies made by a pattern or a mirror carry the copying step and the position in front of the original name. If two elements still have the same name, they get a number and are marked weak; a weak name is never trusted by itself (R-HIST-005). The number follows the places of the elements, the lowest first, because the order of the kernel would differ between systems.
+
+An element made from another one, as the round along an edge, has the name of that edge as the reference stores it: `fillet-2/(extrude-1/line-3/side+extrude-1/region(…)/end)/round`. Names of names would double with every step, so a list of more than 256 characters is replaced by its checksum. An edge where a round face meets itself has no name, since nobody can choose it.
 
@@ -8,3 +10,3 @@
 |---|---|---|
-| Extrude, push-pull | sketch curve; region (sorted IDs of its outline) | side; start, end |
+| Extrude, push-pull | sketch curve; region (sorted IDs of its outline when it was chosen) | side; start, end |
 | Revolve | sketch curve; region | side; start, end (under 360°) |
```
