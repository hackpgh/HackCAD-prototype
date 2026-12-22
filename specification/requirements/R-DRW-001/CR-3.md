---
id: R-DRW-001.CR-3
target: R-DRW-001
kind: correction
version: pending
date: 2026-12-22
issue: "#322"
summary: "as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes"
from: bc5f1e8ecf94
to: f39cad28721b
---

## Clauses

(none)

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-Qt Test and GoogleTest (`tests/shell/drawing_sheets_test.cpp` `theTypeChoosesTheSheet`, `tests/shell/screens/dlg_draw.cpp`, `tests/core/drawing_test.cpp`).
+Qt Test and GoogleTest (`tests/shell/drawing_sheets_test.cpp` `theDialogOffersFourTemplatesAndTheSheetKeepsTheChosenOne`, `tests/shell/screens/dlg_draw.cpp`, `tests/core/drawing_test.cpp`).
 
```
