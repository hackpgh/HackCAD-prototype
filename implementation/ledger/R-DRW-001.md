---
requirement: R-DRW-001
title: Sheets, projection and scale
status: partial
version: 0.21.0
date: 2026-12-25
issue: 67
---

# R-DRW-001 — Sheets, projection and scale

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | partial | #67 | Audit #354: no clause changed; as built. Built: core::drawing layout.cpp and the view sheet_plan: Letter, Tabloid, A4, A3, landscape or portrait, frame and title block, first or third angle from the project type, the flat-part views (top, bottom, isometric) for the Woodworking plan, the largest scale of the units' scales at which the views fit, the larger sheet named when none fits, nothing to draw without a solid body; DLG-DRAW-01 (NewSheetDialog) with a preview read on a background job and Use Tabloid; command add_sheet; drawing_test TC-1 to TC-3, drawing_sheets_test TC-4. No thumbnails of the parts; Casting draws as Plain | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.20.18 | 2026-12-22 | partial | #67 | Re-recorded at 0.20.18 (audit #320): C9, the templates Plain, Shop drawing, Woodworking plan and Casting in New sheet, stored with the sheet (layout), the scale shown in the preview; as built. Status stays partial as before | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.20.14 | 2026-12-22 | partial | #67 | core::drawing layout.cpp and the view sheet_plan: Letter, Tabloid, A4, A3, landscape or portrait, frame and title block, first or third angle from the project type, the flat-part views (top, bottom, isometric) for the Woodworking plan, the largest scale of the units' scales at which the views fit, the larger sheet named when none fits, nothing to draw without a solid body; DLG-DRAW-01 (NewSheetDialog) with a preview read on a background job and Use Tabloid; command add_sheet; drawing_test TC-1 to TC-3, drawing_sheets_test TC-4. No thumbnails of the parts; Casting draws as Plain | [Drawing sheets](../narrative/architecture/drawings.md) |
