---
id: R-WOOD-005.CR-2
target: R-WOOD-005
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: a9640c9fa170
to: c474fe94994e
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** two sides 10 × 30 in of 0.71 in plywood, 24 in apart inside, and a shelf 24 × 10 between them,
+**Given** two sides 10 × 30 in of 3/4 in birch plywood (0.71 in), 24 in apart inside, and a shelf 24 × 10 between them,
 **when** a dado is made at both ends,
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,3 +8,3 @@
 
-**Given** two parts 1/8 in apart, and a dado 0.68 in deep in a 0.71 in side,
+**Given** two parts 1/8 in apart, and a dado 0.68 in deep in a side of 3/4 in birch plywood (0.71 in),
 **when** each joint is asked for,
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: One joint between two parts
+verifies: [C8]
+---
+
+GoogleTest. Automated: core tests `joint.parts_apart_and_grooves_too_deep_are_refused` and `joint.a_table_frame_gets_eight_mortise_and_tenon_joints_in_one_step`.
+
+**Given** a shelf joined to a side with a dado,
+**when** a dowel joint between the same two parts is asked for,
+**then** it is refused as they are joined already.
```
