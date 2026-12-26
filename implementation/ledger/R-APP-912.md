---
requirement: R-APP-912
title: Smooth view with large models
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 141
---

# R-APP-912 — Smooth view with large models

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #141 | Audit #354: C4 as built: lighter meshes keep the outline within a pixel unless the frame rate cannot be held otherwise. Built: render::lighten (src/render/detail.cpp): vertex-clustering levels per body made the first time the camera moves; while it moves, bodies in view over 500,000 triangles get the lightest level within half a pixel, then coarser ones for the smallest on screen until the frame fits (C2 before C4); full meshes 250 ms after the camera stops (Viewport::SETTLE_MS); HackCAD --measure-orbit [triangles] prints frame times, within_16_7_ms, on_refresh and full_detail_ms; viewport_detail_test (TC-1, TC-2), scene_tests, self_measure_test; C1 not measured on the floor (TC-M1 is the developer's) | [Speed on the hardware floor](../narrative/architecture/performance.md), [3D view](../narrative/architecture/viewport.md) |
| 0.2.0 | 2026-12-22 | implemented | #141 | render::lighten (src/render/detail.cpp): vertex-clustering levels per body made the first time the camera moves; while it moves, bodies in view over 500,000 triangles get the lightest level within half a pixel, then coarser ones for the smallest on screen until the frame fits (C2 before C4); full meshes 250 ms after the camera stops (Viewport::SETTLE_MS); HackCAD --measure-orbit [triangles] prints frame times, within_16_7_ms, on_refresh and full_detail_ms; viewport_detail_test (TC-1, TC-2), scene_tests, self_measure_test; C1 not measured on the floor (TC-M1 is the developer's) | [Speed on the hardware floor](../narrative/architecture/performance.md), [3D view](../narrative/architecture/viewport.md) |
