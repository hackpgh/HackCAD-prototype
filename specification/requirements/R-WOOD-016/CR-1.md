---
id: R-WOOD-016.CR-1
target: R-WOOD-016
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 93fc9555a94d
to: 824f32614c7b
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,4 +8,4 @@
 
-**Given** a part named `Shelf, "upper"`, 0.71 × 10 × 24 1/2 in,
+**Given** a part named `Shelf, "upper"`, 23/32 × 10 × 24 1/2 in,
 **when** saved as CSV and read by a standard CSV reader,
-**then** there is a header and one row with that exact name, length `24 1/2` and 24.5, and thickness `23/32` and 0.71.
+**then** there is a header and one row with that exact name, length `24 1/2` and 24.5, and thickness `23/32` and 0.719 (rounded).
```
