---
requirement: R-XCH-003
title: "Export sheet: choose, name and save"
status: partial
version: 0.20.5
date: 2026-12-21
issue: 53
---

# R-XCH-003 — Export sheet: choose, name and save

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.5 | 2026-12-21 | partial | #53 | STEP can be chosen beside STL, with its kind and one file or one for each body, remembered for each format (C2); references are not offered and never written (C3). Not met yet: 3MF is disabled and DXF, SVG and PDF are not shown (C2) | [Export](../narrative/architecture/export.md) |
| 0.20.5 | 2026-12-21 | partial | #51 | ExportDialog (DLG-EXPORT-01) by Ctrl/Cmd+E with preview, sizes, names, folder, bed warning, files that are there, cancel and all files or none (C1, C4 to C7). Not met yet: only STL can be chosen, 3MF and STEP are disabled and DXF, SVG and PDF not shown (C2); there are no reference bodies to leave out (C3) | [Export](../narrative/architecture/export.md) |
