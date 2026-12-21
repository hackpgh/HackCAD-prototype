---
requirement: R-SKT-054
title: Axes stay visible while a sketch is open
status: implemented
version: 0.20.2
date: 2026-12-21
issue: 298
---

# R-SKT-054 — Axes stay visible while a sketch is open

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.2 | 2026-12-21 | implemented | #298 | The zero lines are in the view while a sketch is open: SketchAxes of sketch_axes.h draws the sketch's x and y and the project's X, Y and Z lines that lie in the plane, 1.5 px at 70 % between the region fills and the shapes, cut to the view by render::part_in_view(); the origin planes stay out of an open sketch in a project without bodies too | [Sketches on planes and faces](../narrative/architecture/sketches.md), [3D view](../narrative/architecture/viewport.md) |
