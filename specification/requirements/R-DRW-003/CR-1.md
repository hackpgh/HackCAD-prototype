---
id: R-DRW-003.CR-1
target: R-DRW-003
kind: editorial
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "audit (#320): coverage notes on test cases for modules tested only indirectly"
from: c5836615e4aa
to: add9382e8714
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -11 +11,3 @@
 **then** it reads Table top, 3/4 in MDF, 1:4, in, Sam, Sheet 1 of 2; then Router top and MDF, sealed; then 3/4 in MDF. A part without stock has an empty material cell.
+
+Coverage note (audit #320): `src/core/drawing/title_block.cpp` has no test of its own; `tests/core/drawing_test.cpp` reaches it only through sheets, so the override and empty-material cases of C2 and C3 are checked there indirectly.
```
