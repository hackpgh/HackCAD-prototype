---
id: R-DRW-003.CR-2
target: R-DRW-003
kind: correction
version: pending
date: 2026-12-22
issue: "#322"
summary: "as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes"
from: add9382e8714
to: 530511fbd394
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-Coverage note (audit #320): `src/core/drawing/title_block.cpp` has no test of its own; `tests/core/drawing_test.cpp` reaches it only through sheets, so the override and empty-material cases of C2 and C3 are checked there indirectly.
+Tested directly in `tests/core/title_block_test.cpp` (the cells from the model, a typed cell kept until it is cleared, the empty material cell, the units and the sheet number) and through sheets in `tests/core/drawing_test.cpp`.
```
