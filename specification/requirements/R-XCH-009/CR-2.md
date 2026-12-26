---
id: R-XCH-009.CR-2
target: R-XCH-009
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: "The PDF options as built: this sheet or all, left-out dimensions, no sheet, write failure, ways in (#354)"
from: a32372b49efd
to: ce3848c48580
---

## Clauses

@ meta.source
- [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5, F-XCH-4.C6, SRC-15#p52, SRC-15#p59, SRC-16#p18]
+ [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5, F-XCH-4.C6, SRC-15#p52, SRC-15#p59, SRC-16#p18, F-XCH-4.AC8]
@ C8 insert after C7
+ A-UI-1 MUST offer in the PDF options "All sheets", which is preselected, and "This sheet", the one open in Drawing, and show each page as the file will have it, with its number and its scale and paper size.
@ C9 insert after C8
+ A-UI-1 MUST say in the PDF options how many dimensions are left out because they lost their edge, offer "Show me", which goes to the first of them, and still export.
@ C10 insert after C9
+ A-UI-1 MUST show for a project without a sheet "There's no drawing yet" with "New drawing", and keep "Export PDF" off.
@ C11 insert after C10
+ A-UI-1 MUST keep the options open and say why when the file cannot be written.
@ C12 insert after C11
+ A-UI-1 MUST open the PDF options with "Export PDF" and Ctrl/Cmd+E in Drawing, and with the format PDF of the export sheet.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,11 @@
+---
+id: TC-3
+title: The PDF options
+verifies: [C3, C8, C9, C10, C11, C12]
+---
+
+Qt Test, `tests/shell/sheet_pdf_test.cpp` (`dialogShowsAndWritesThePages`, `oneSheetAlone`, `lostDimensionsAreLeftOut`, `aFileThatCannotBeWritten`, `withoutASheet`, `waysIn`).
+
+**Given** a project with two sheets, one with a dimension whose hole is suppressed, and a project without a sheet.
+**When** the PDF options are opened by each way, the pages are turned, one sheet or all are exported, and a file is chosen that cannot be written.
+**Then** the pages and the file have the sheets chosen; the lost dimension is counted, left out and shown on "Show me"; without a sheet "New drawing" is offered; and the options stay open with the reason when nothing can be written.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** CI parses the PDF and measures it; a person measures a print.
+
+The PDF options show the pages before anything is written, so that a member sees the scale and what is left out.
```
