---
requirement: R-PRT-003
title: Bed check
status: implemented
version: 0.2.0
date: 2026-12-20
issue: 48
---

# R-PRT-003 — Bed check

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-20 | implemented | #48 | The view bed_check compares every body, as modelled and turned a quarter turn, with the build volume, with the excess per axis and fits if turned (C1 to C3, C7); BedLine checks again after each rebuild and shows the line in the status bar of 3D print projects with Split for printing, Orient (disabled, to come) and red outlines (C4 to C6) | [Printers and the bed check](../narrative/architecture/printers.md) |
