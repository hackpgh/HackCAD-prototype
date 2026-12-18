---
id: R-FEAT-011.CR-1
target: R-FEAT-011
kind: correction
version: 0.14.4
date: 2026-12-18
issue: "#40"
summary: "as built (#40): badges beside the middle of each edge; Flip side per group; a size that fits is offered; Same as takes a group, a parameter is typed in the size; all picked edges turn red; the tests are named; R-FEAT-010 TC-3's last part is not met"
from: 7e505142f5f2
to: 32e05c356bdc
---

## Clauses

@ C3 edit
~ A-EVAL-1 MUST exchange the two faces {+of a group's edges +}with Flip side,{+ which each group has on its own,+} and keep the same face first along a whole chain.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the removed volumes are 80, 160 and 103.923 mm³ (± 0.01).
+
+Test: `fillet_test` `chamfer.by_distance_two_distances_and_angle`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the new face makes 45.0° (± 0.01°) with the horizontal.
+
+Test: `fillet_test` `chamfer.the_label_tab_slopes_at_the_angle`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** on all four sides the 4 mm are on the top; after switching twice the same edges and values are there.
+
+Tests: `fillet_test` `chamfer.flip_side_swaps_the_faces_on_every_edge` (the faces, by the area of the top), and `viewport_fillet_test` `switchingKeepsTheEdges` (the panel, by Flip side and the keys F and C), also at 200 %.
```
