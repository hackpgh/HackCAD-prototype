---
requirement: R-FEAT-002
title: Extrude regions with direction, start, taper and operation
status: implemented
version: 0.19.8
date: 2026-12-21
issue: 307
---

# R-FEAT-002 — Extrude regions with direction, start, taper and operation

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.8 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Extrude, Revolve, Sweep and Loft](../narrative/architecture/model-tools.md) |
| 0.14.9 | 2026-12-19 | implemented | #263 | C9 is tested: a negative distance on One side typed in the panel is stored as the length with reverse and the body goes the other way | [Extrude, Revolve, Sweep and Loft](../narrative/architecture/model-tools.md) |
| 0.14.9 | 2026-12-18 | implemented | #249 | Extrude started with a finished sketch selected takes its material regions at once (C10) | [Extrude, Revolve, Sweep and Loft](../narrative/architecture/model-tools.md) |
| 0.10.35 | 2026-12-17 | partial | #29 | Extrude of one or more regions: New body, Join, Cut, Intersect on one body; One side, Symmetric, Two distances, To face; start offset; taper; units, formulas and =name; a minus is the other direction. Steps extrude v3 in eval/model_steps.cpp, kernel extrude.cpp; panel ExtrudePanel, tool ExtrudeMode. Not built: the preview while typing (red ghost), the history label of a parameter | [Adding a feature](../narrative/architecture/adding-a-feature.md), [Rebuilding the model](../narrative/architecture/rebuilding.md), [Kernel adapter](../narrative/architecture/kernel.md) |
| 0.10.35 | 2026-12-17 | partial | #29 | Extrude of one or more regions: New body, Join, Cut, Intersect on one body; One side, Symmetric, Two sides, To face; start offset; taper; units, formulas and =name; a minus is the other direction. Steps extrude v3 in eval/model_steps.cpp, kernel extrude.cpp; panel ExtrudePanel, tool ExtrudeMode. Not built: the preview while typing (red ghost), the history label of a parameter | [Adding a feature](../narrative/architecture/adding-a-feature.md), [Rebuilding the model](../narrative/architecture/rebuilding.md), [Kernel adapter](../narrative/architecture/kernel.md) |
