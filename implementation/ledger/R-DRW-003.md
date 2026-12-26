---
requirement: R-DRW-003
title: Title block and sheets that follow the model
status: partial
version: 0.21.0
date: 2026-12-25
issue: 67
---

# R-DRW-003 — Title block and sheets that follow the model

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | partial | #67 | Audit #354: no clause changed; "drawn by" is still not filled from the member. Built: title_block.cpp: part, material, scale, sheet size, date, units and projection filled from the model unless typed (set_title_cell; cleared returns to the model); a sheet keeps only places and settings, its lines are computed from the bodies each time it is read, so it follows the part; a view of a failing or deleted part keeps its place and says why; drawing_test TC-1, TC-2 (a part of 50 features within 1 s), C6, drawing_sheets_test TC-3. Drawn by is not filled from the member | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.20.18 | 2026-12-22 | partial | #67 | Re-recorded at 0.20.18 (audit #320): the clauses read against the page and the code; no change in the code since #67; 'drawn by' from the member is still not filled, so partial | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-22 | partial | #67 | title_block.cpp: part, material, scale, sheet size, date, units and projection filled from the model unless typed (set_title_cell; cleared returns to the model); a sheet keeps only places and settings, its lines are computed from the bodies each time it is read, so it follows the part; a view of a failing or deleted part keeps its place and says why; drawing_test TC-1, TC-2 (a part of 50 features within 1 s), C6, drawing_sheets_test TC-3. Drawn by is not filled from the member | [Drawing sheets](../narrative/architecture/drawings.md) |
