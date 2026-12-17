---
requirement: R-FEAT-002
title: Extrude regions with direction, start, taper and operation
status: partial
version: 0.10.35
date: 2026-12-17
issue: 29
---

# R-FEAT-002 — Extrude regions with direction, start, taper and operation

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.35 | 2026-12-17 | partial | #29 | Extrude of one or more regions: New body, Join, Cut, Intersect on one body; One side, Symmetric, Two distances, To face; start offset; taper; units, formulas and =name; a minus is the other direction. Steps extrude v3 in eval/model_steps.cpp, kernel extrude.cpp; panel ExtrudePanel, tool ExtrudeMode. Not built: the preview while typing (red ghost), the history label of a parameter | [Adding a feature](../narrative/architecture/adding-a-feature.md), [Rebuilding the model](../narrative/architecture/rebuilding.md), [Kernel adapter](../narrative/architecture/kernel.md) |
| 0.10.35 | 2026-12-17 | partial | #29 | Extrude of one or more regions: New body, Join, Cut, Intersect on one body; One side, Symmetric, Two sides, To face; start offset; taper; units, formulas and =name; a minus is the other direction. Steps extrude v3 in eval/model_steps.cpp, kernel extrude.cpp; panel ExtrudePanel, tool ExtrudeMode. Not built: the preview while typing (red ghost), the history label of a parameter | [Adding a feature](../narrative/architecture/adding-a-feature.md), [Rebuilding the model](../narrative/architecture/rebuilding.md), [Kernel adapter](../narrative/architecture/kernel.md) |
