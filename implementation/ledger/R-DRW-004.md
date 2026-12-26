---
requirement: R-DRW-004
title: Dimensions by clicking edges
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 68
---

# R-DRW-004 — Dimensions by clicking edges

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #68 | Audit #354: C8 as built: a dimension whose edge is only likely keeps its last value, is marked and is left out of exports until accepted, repaired or removed. Built: Dimension tool (D): a length, diameter, radius, distance or angle from picked edges and corners, measured in the model at any scale (drawing/dimensions, dimension, dimension_layout; DimensionTool, SheetPaper); edges held by name, corners by the edges that meet there (attach/corner); a lost or only likely one keeps its last value in amber and is left out by the argument exported of the view sheet, which the PDF export (#70) will use; repaired, accepted, moved and removed as commands; labels in the units of the document; refused in isometric views; sheet_dimension tests TC-2, TC-3, TC-5, sheet_dimensions_test TC-1, TC-4 | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-25 | implemented | #68 | Dimension tool (D): a length, diameter, radius, distance or angle from picked edges and corners, measured in the model at any scale (drawing/dimensions, dimension, dimension_layout; DimensionTool, SheetPaper); edges held by name, corners by the edges that meet there (attach/corner); a lost or only likely one keeps its last value in amber and is left out by the argument exported of the view sheet, which the PDF export (#70) will use; repaired, accepted, moved and removed as commands; labels in the units of the document; refused in isometric views; sheet_dimension tests TC-2, TC-3, TC-5, sheet_dimensions_test TC-1, TC-4 | [Drawing sheets](../narrative/architecture/drawings.md) |
