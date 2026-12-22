---
id: R-DRW-001.CR-2
target: R-DRW-001
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: 8d9817dd6801
to: bc5f1e8ecf94
---

## Clauses

@ meta.source
- [F-DRW-1.C2, F-DRW-1.C3, F-DRW-1.AC1, F-DRW-1.AC2]
+ [F-DRW-1.C2, F-DRW-1.C3, F-DRW-1.AC1, F-DRW-1.AC2, F-DRW-1.AC7]
@ C9 insert after C8
+ A-UI-1 MUST offer the templates Plain, Shop drawing, Woodworking plan and Casting in the new-sheet dialog, store the choice with the sheet, and show the scale it picked in the preview before the sheet is made.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Templates and the scale in the dialog
+verifies: [C9]
+---
+
+Qt Test and GoogleTest (`tests/shell/drawing_sheets_test.cpp` `theTypeChoosesTheSheet`, `tests/shell/screens/dlg_draw.cpp`, `tests/core/drawing_test.cpp`).
+
+**Given** a project with a box.
+
+**When** New sheet opens and a sheet is made.
+
+**Then** the preview shows a scale before Create; the template list names Plain, Shop drawing, Woodworking plan and Casting; the sheet keeps its template as `layout`.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** GoogleTest for positions and scales; Qt Test for the dialog.
+
+**New sheet.** The dialog offers the four sheets, both projections and the four templates, and shows the scale it picked before Create (C9).
```
