---
requirement: R-XCH-003
title: "Export sheet: choose, name and save"
status: implemented
version: 0.21.1
date: 2026-12-30
issue: 361
---

# R-XCH-003 — Export sheet: choose, name and save

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.1 | 2026-12-30 | implemented | #361 | C2 as built: DXF and SVG also for one selected sketch and nothing else, through the same options as its right-click menu; with two sketches, or a sketch and a body, they stay disabled | [Export](../narrative/architecture/export.md) |
| 0.21.1 | 2026-12-25 | implemented | #53 | Audit #354: C1 to C7 as built: 3MF, STEP and STL for bodies, DXF and SVG once a flat face is selected, PDF for the sheets, references left out; in Drawing Ctrl/Cmd+E opens the PDF options. A sketch is exported from its right-click menu, not from this sheet. Built: ExportDialog (DLG-EXPORT-01) by Ctrl/Cmd+E with preview, sizes, names, folder, bed warning, files that are there, cancel, and all files or none | [Export](../narrative/architecture/export.md) |
| 0.20.5 | 2026-12-21 | partial | #53 | STEP can be chosen beside STL, with its kind and one file or one for each body, remembered for each format (C2); references are not offered and never written (C3). Not met yet: 3MF is disabled and DXF, SVG and PDF are not shown (C2) | [Export](../narrative/architecture/export.md) |
| 0.20.5 | 2026-12-21 | partial | #51 | ExportDialog (DLG-EXPORT-01) by Ctrl/Cmd+E with preview, sizes, names, folder, bed warning, files that are there, cancel and all files or none (C1, C4 to C7). Not met yet: only STL can be chosen, 3MF and STEP are disabled and DXF, SVG and PDF not shown (C2); there are no reference bodies to leave out (C3) | [Export](../narrative/architecture/export.md) |
