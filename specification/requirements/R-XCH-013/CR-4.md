---
id: R-XCH-013.CR-4
target: R-XCH-013
kind: correction
version: pending
date: 2026-12-22
issue: "#322"
summary: "as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes"
from: c8fb531df962
to: 00d9415e411e
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-Coverage note (audit #320): `src/shell/cutting_job.cpp`, which takes the contours and writes the file for the dialog, has no test of its own; `tests/shell/cutting_dialog_test.cpp` reaches it only through the dialog.
+The dialog's side is `tests/shell/cutting_dialog_test.cpp`; `src/shell/cutting_job.cpp` (the profiles, the options as JSON, the report, closing gaps, writing the file and the operation chosen for a contour) has `tests/shell/cutting_job_test.cpp`.
```
