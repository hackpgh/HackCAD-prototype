---
id: R-FEAT-035.CR-1
target: R-FEAT-035
kind: correction
version: 0.14.5
date: 2026-12-18
issue: "#43"
summary: "as built (#43): the middle plane is a body's; Mirror's words are its description and card; the notices are quoted; TC-2 of R-FEAT-035 uses blocks; the tests are named"
from: 65b715a9d8b1
to: 4a71d8198c44
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the volumes are 12,000, 4,000 and 4,000 mm³; the result has A's ID, name and material; there is one body, and in the last case two.
+
+Test: `mirror_test` `join_cut_and_intersect`; in the window `viewport_pattern_test` `combineCutsOneWithAnother`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a gear body and a Ø60 table that touches its top face.
+**Given** a 60 × 60 × 5 mm body standing for the gear and a 20 × 20 × 10 mm table that touches its top face.
 
@@ -13 +13,3 @@
 **Then** the part has one body with the sum of both volumes.
+
+Test: `mirror_test` `touching_on_a_face_joins`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the codes are bodies_do_not_touch, touches_on_edge_only and nothing_left.
+
+Test: `mirror_test` `the_three_errors`; an intersect that leaves nothing is nothing_left too.
```
