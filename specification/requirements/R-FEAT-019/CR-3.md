---
id: R-FEAT-019.CR-3
target: R-FEAT-019
kind: correction
version: 0.20.10
date: 2026-12-21
issue: 310
summary: "as built (#310): the refusal of C8 is guarded by tests; TC-4 verifies C8 and names them"
from: d8d4e8a717e6
to: 7e3e1d87a624
---

## Clauses

(none)

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -3,3 +3,3 @@
 title: A damaged independent copy
-verifies: [C7]
+verifies: [C7, C8]
 ---
@@ -12,2 +12,2 @@
 
-Test: `kept_shape_test` `a_damaged_mirror_copy_says_so`, `a_copy_without_the_names_of_its_faces_says_so`. The refusal of C8 has no test: no shape is known that the app builds and cannot read back.
+Test: `kept_shape_test` `a_damaged_mirror_copy_says_so`, `a_copy_without_the_names_of_its_faces_says_so`. C8, with a reader that fails in place of the kernel's: `kept_shape_test` `a_shape_that_cannot_be_read_back_is_refused` (the refusal "The mirror's shape cannot be kept" with the reason), `unlinking_what_cannot_be_unlinked_is_refused_without_a_change` (a mirror of steps, and a mirror that does not build; the project is identical after each).
```
