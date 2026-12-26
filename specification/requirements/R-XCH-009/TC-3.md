---
id: TC-3
title: The PDF options
verifies: [C3, C8, C9, C10, C11, C12]
---

Qt Test, `tests/shell/sheet_pdf_test.cpp` (`dialogShowsAndWritesThePages`, `oneSheetAlone`, `lostDimensionsAreLeftOut`, `aFileThatCannotBeWritten`, `withoutASheet`, `waysIn`).

**Given** a project with two sheets, one with a dimension whose hole is suppressed, and a project without a sheet.
**When** the PDF options are opened by each way, the pages are turned, one sheet or all are exported, and a file is chosen that cannot be written.
**Then** the pages and the file have the sheets chosen; the lost dimension is counted, left out and shown on "Show me"; without a sheet "New drawing" is offered; and the options stay open with the reason when nothing can be written.
