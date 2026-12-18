---
id: R-FEAT-012.CR-1
target: R-FEAT-012
kind: correction
version: 0.14.4
date: 2026-12-18
issue: "#40"
summary: "as built (#40): badges beside the middle of each edge; Flip side per group; a size that fits is offered; Same as takes a group, a parameter is typed in the size; all picked edges turn red; the tests are named; R-FEAT-010 TC-3's last part is not met"
from: cc699eddf9fe
to: 5e87148c9eb7
---

## Clauses

@ C3 edit
~ A-KERN-1 MUST return which edge or corner fails, the radius asked for, and the size of the neighbouring face that limits [-it.-]{+it; A-EVAL-1 MUST then offer half the room beside the edge, rounded down to 0.1 mm, as "Try 1.5 mm".+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** there are four corner patches; at 20 points on each border the normals differ by less than 0.5°; the solid is closed. With Standard the result is closed or reports the failing corner.
+
+Test: `fillet_test` `fillet.a_smooth_blend_fills_each_corner_with_one_patch`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the first error holds the edge's name, 5 mm and 3 mm. The second has code blend_failed, and the first suggested fix is "Use standard corners", which builds.
+
+Test: `fillet_test` `fillet.what_went_wrong_names_the_edge_the_radius_and_the_room`; the failing blend comes from `model_rounds::set_blend`.
```
