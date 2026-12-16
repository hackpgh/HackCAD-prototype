---
id: R-HIST-006.CR-1
target: R-HIST-006
kind: revision
version: 0.10.14
date: 2026-12-16
issue: "#28"
summary: "as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time"
from: 1c7579fb7e83
to: 825758961dc5
---

## Clauses

@ C2 edit
~ A-EVAL-1 MUST keep a sketch whose face is lost{+ or likely+} on its last known plane, with all its geometry, in state check, and build the steps that use it.
@ C10 edit
~ A-UI-1 MUST show "Nothing similar was found · click an edge in the model" (or "a {+flat +}face", "a corner") when there is no candidate.
@ C11 insert after C10
+ When a file is opened and a sketch does not find its face, A-DOC-1 MUST keep it where the fingerprint says that the face was, in state check, and MUST NOT count this as a change of the file.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `resolver.builds_no_part_of_a_fillet`.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `attachment.stays_where_it_was_when_its_face_is_gone` and `repair.the_step_under_a_sketch_is_deleted`.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `repair.a_guess_waits_for_somebody` and `repair.a_projected_edge_is_followed_again`, for sketches and projected edges. The steps below follow with the first step type that takes edges.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `repair.the_step_under_a_sketch_is_deleted`, for a sketch on the deleted step. Naming the users before the deletion follows with the command in the timeline.
 
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `repair.says_the_same_after_reopening` and `repair.a_sketch_stays_where_it_was_when_a_file_is_opened`, with sketches; switching the maker back on is tested with steps in `resolver.says_when_the_maker_is_suppressed`.
 
--- a/TC-6.md
+++ b/TC-6.md
@@ -6,3 +6,3 @@
 
-Qt Test.
+Qt Test `viewport_repair_test`, with a sketch and a projected edge; the steps below follow with the first step type that takes edges.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A step that misses a face, edge or corner is not built, not even partly: rounding seven of eight edges without a word would be a silent change. The card on the step lists each missing item in words, for example "Edge between Top face and Side 3 · was made by Extrude 1", and highlights the closest match. There is one exception. A sketch whose face has gone is kept on its last known plane with everything in it, is marked "check", and the steps built on it still work, so nothing the member drew is at risk.
+**Requirement.** A step that misses a face, edge or corner is not built, not even partly: rounding seven of eight edges without a word would be a silent change. The card on the step lists each missing item in words, for example "Edge between Top face and Side 3 · was made by Extrude 1", and highlights the closest match. There is one exception. A sketch whose face has gone is kept on its last known plane with everything in it, is marked "check", and the steps built on it still work, so nothing the member drew is at risk. The same holds when a file is opened by another version that does not find the face: the stored description says where the sketch lay.
 
```
