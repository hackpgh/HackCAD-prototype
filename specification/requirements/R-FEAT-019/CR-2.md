---
id: R-FEAT-019.CR-2
target: R-FEAT-019
kind: correction
version: 0.20.8
date: 2026-12-21
issue: "#306"
summary: "as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens"
from: bcfc6edd7dea
to: d8d4e8a717e6
---

## Clauses

@ C7 insert after C6
+ A-EVAL-1 MUST report the mirror as one that cannot be read, open the rest of the project and go on running, when the kept shape of an independent copy, or the names of its faces, is damaged.
@ C8 insert after C7
+ A-DOC-1 MUST refuse to switch Keep linked off, with the reason and without a change, when the copy's shape could not be read back from the project.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A damaged independent copy
+verifies: [C7]
+---
+
+GoogleTest, core, with the project opened and rebuilt in a process of its own.
+
+**Given** a plate with a hole and its mirror copy with Keep linked off, whose kept shape is cut off, altered or oversized as in R-XCH-006 TC-4, or whose list of face names is missing.
+**When** each project is opened and rebuilt.
+**Then** the process does not crash, the plate is built, and the mirror says that its kept shape, or the names of its faces, cannot be read.
+
+Test: `kept_shape_test` `a_damaged_mirror_copy_says_so`, `a_copy_without_the_names_of_its_faces_says_so`. The refusal of C8 has no test: no shape is known that the app builds and cannot read back.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Mirror makes a matching copy on the other side of a plane, a flat face or the middle plane of a body, such as a rail. The middle plane is taken from the body's size, so a longer rail moves the copy. The copy is an exact mirror image and nothing more: holes stay holes of the same size. It follows the original until the member switches Keep linked off; it then keeps its present shape and can no longer be linked again (assumed). Its description says "Makes a matching copy on the other side"; the card of its toolbar button says it in short, "Copy to the other side".
+**Requirement.** Mirror makes a matching copy on the other side of a plane, a flat face or the middle plane of a body, such as a rail. The middle plane is taken from the body's size, so a longer rail moves the copy. The copy is an exact mirror image and nothing more: holes stay holes of the same size. It follows the original until the member switches Keep linked off; it then keeps its present shape and can no longer be linked again (assumed). The shape it keeps is read back once before the link is given up, so that no work is lost, and checked in full whenever the project is opened. Its description says "Makes a matching copy on the other side"; the card of its toolbar button says it in short, "Copy to the other side".
 
```
