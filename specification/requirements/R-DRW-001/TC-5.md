---
id: TC-5
title: Templates and the scale in the dialog
verifies: [C9]
---

Qt Test and GoogleTest (`tests/shell/drawing_sheets_test.cpp` `theDialogOffersFourTemplatesAndTheSheetKeepsTheChosenOne`, `tests/shell/screens/dlg_draw.cpp`, `tests/core/drawing_test.cpp`).

**Given** a project with a box.

**When** New sheet opens and a sheet is made.

**Then** the preview shows a scale before Create; the template list names Plain, Shop drawing, Woodworking plan and Casting; the sheet keeps its template as `layout`.
