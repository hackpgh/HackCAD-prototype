---
requirement: R-XCH-001
title: Write STL files
status: implemented
version: 0.20.5
date: 2026-12-21
issue: 51
---

# R-XCH-001 — Write STL files

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.5 | 2026-12-21 | implemented | #51 | exchange::write_stl writes binary or ASCII STL in mm or inches as a pure function (C1, C2, C5), kernel::accurate_mesh measures the mesh of curved faces and refines it to the tolerance of Draft, Normal or Fine (C3), one file per body or one for all (C4), outward and consistent triangles (C6), and hc_plan_export tells triangles and size before writing (C7) | [Export](../narrative/architecture/export.md) |
