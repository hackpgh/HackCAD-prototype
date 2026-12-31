---
requirement: R-CAM-019
title: Export a side with layers by depth
status: implemented
version: 0.2.0
date: 2026-12-31
issue: 94
---

# R-CAM-019 — Export a side with layers by depth

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-31 | implemented | #94 | Each side is written as DXF or SVG with a layer for every cut and depth, the pin holes on PINS and the zero as origin; an open outline is refused with its operation and place; read back by a test, not opened in another CAM program | [Jobs that cut both sides](../narrative/architecture/two-sided-jobs.md) |
