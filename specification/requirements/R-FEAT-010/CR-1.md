---
id: R-FEAT-010.CR-1
target: R-FEAT-010
kind: correction
version: 0.14.4
date: 2026-12-18
issue: "#40"
summary: "as built (#40): badges beside the middle of each edge; Flip side per group; a size that fits is offered; Same as takes a group, a parameter is typed in the size; all picked edges turn red; the tests are named; R-FEAT-010 TC-3's last part is not met"
from: 683155a59a42
to: 3b37c9f7155c
---

## Clauses

@ C7 edit
~ A-UI-1 MUST show the group letter [-on-]{+beside the middle of+} each picked {+edge, where it leaves the +}edge{+ free to be clicked,+} and move an edge to another group when its badge is dragged there.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the first volume is 23,845.487 mm³ (± 0.01) with 10 faces; the two results with both groups have equal volumes.
+
+Test: `fillet_test` `groups_are_rounded_together_whatever_their_letters`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** A and B are 10 and C is 4; the second change is refused, naming A and B.
+
+Test: `fillet_test` `a_group_takes_its_radius_from_another_or_a_parameter`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** all rib and rim root edges and inside vertical edges are in group A and no outside edge; the block gives its whole loop, or one edge; after the change the loop includes the new arc.
+
+Test: `fillet_test` `inside_corners_are_the_roots_of_rim_and_rib` and `a_tangent_chain_follows_the_outline`. Its last part is not met yet: rounding a corner of the sketch renames the region it closes (R-SKT-011 C3 names a region from its entities, and the new arc is one), so the extrude and every edge of its top lose their names and the fillet its edges.
--- a/TC-4.md
+++ b/TC-4.md
@@ -13 +13,3 @@
 **Then** B has three edges, group A disappears, and B keeps its letter.
+
+Test: `viewport_fillet_test` `badgesMoveEdgesBetweenGroups`, also at 200 %.
```
