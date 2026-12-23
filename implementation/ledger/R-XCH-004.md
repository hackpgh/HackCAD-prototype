---
requirement: R-XCH-004
title: Write 3MF with colours and slots
status: partial
version: 0.2.0
date: 2026-12-23
issue: 52
---

# R-XCH-004 — Write 3MF with colours and slots

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-23 | partial | #52 | exchange::write_3mf writes each body as a named object in millimetres (C1), its slot as the extruder (C2), faces with their own slot painted, paint_color for Bambu Studio and slic3rpe:mmu_segmentation for PrusaSlicer (C3, C4), plates with the places of the Print tab (C5), the project's name and HackCAD's version (C6), at most 16 slots painted with a note above (C7); a zip of XML through core/zip.h, no library. Read back by its own reader and checked with unzip -t and xmllint; TC-M1, loading the file in both slicers, has not been done | [Export](../narrative/architecture/export.md) |
