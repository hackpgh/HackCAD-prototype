---
requirement: R-XCH-009
title: Drawing sheets to PDF
status: implemented
version: 0.21.1
date: 2026-12-25
issue: 70
---

# R-XCH-009 — Drawing sheets to PDF

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.1 | 2026-12-25 | implemented | #70 | Audit #354: C8 to C12 as built: All sheets or This sheet, the count of dimensions left out with Show me, no drawing yet, a file that cannot be written, the ways in; the print with a ruler (TC-M1) is still to be done by hand. Built: one function draws a sheet on the screen, in the preview and in the file; sheetsToPdf writes the sheets with Qt's PDF writer, one page of the exact size each, with embedded fonts, the wish to print at actual size and the same bytes for the same sheets; dimensions that lost their edge are left out and counted in the PDF options; sheet_pdf_test TC-1 and TC-2 with a reader of its own; the print with a ruler, TC-M1, is still to be done by hand | [Drawing sheets](../narrative/architecture/drawings.md), [Export](../narrative/architecture/export.md) |
| 0.2.0 | 2026-12-25 | implemented | #70 | one function draws a sheet on the screen, in the preview and in the file; sheetsToPdf writes the sheets with Qt's PDF writer, one page of the exact size each, with embedded fonts, the wish to print at actual size and the same bytes for the same sheets; dimensions that lost their edge are left out and counted in the PDF options; sheet_pdf_test TC-1 and TC-2 with a reader of its own; the print with a ruler, TC-M1, is still to be done by hand | [Drawing sheets](../narrative/architecture/drawings.md), [Export](../narrative/architecture/export.md) |
