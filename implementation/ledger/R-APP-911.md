---
requirement: R-APP-911
title: Fast start on the slowest supported computer
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 141
---

# R-APP-911 — Fast start on the slowest supported computer

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #141 | Audit #354: C3 as built: the cases are sketch_drag_200, preview_extrude_200 and rebuild_50. Built: HackCAD --measure-startup (src/shell/self_measure.cpp): opens an empty woodworking document with temporary settings and recovery, prints process_start, window_shown, core_ready and first_frame in ms since the system started the process, exits 0; C3's cases are the existing sketch_drag_200, preview_extrude_200 and rebuild_50; self_measure_test (TC-1); C1 and C3 not measured on the floor (TC-M1 is the developer's) | [Speed on the hardware floor](../narrative/architecture/performance.md) |
| 0.2.0 | 2026-12-22 | implemented | #141 | HackCAD --measure-startup (src/shell/self_measure.cpp): opens an empty woodworking document with temporary settings and recovery, prints process_start, window_shown, core_ready and first_frame in ms since the system started the process, exits 0; C3's cases are the existing sketch_drag_200, preview_extrude_200 and rebuild_50; self_measure_test (TC-1); C1 and C3 not measured on the floor (TC-M1 is the developer's) | [Speed on the hardware floor](../narrative/architecture/performance.md) |
