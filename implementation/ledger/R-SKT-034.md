---
requirement: R-SKT-034
title: "Corner groups: one value for many corners"
status: implemented
version: 0.10.36
date: 2027-01-02
issue: 455
---

# R-SKT-034 — Corner groups: one value for many corners

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.36 | 2027-01-02 | implemented | #455 | C10, C11: a corner takes only its own old pieces again, also after the shape was sharp for a change (take_old_pieces); with_sizes() sends parameters through with_corners(), so no dimension is lost; corners_fit() refuses an arc on the far side of its corner; the reason of a lost region names corners that are larger than fits | [Corners of a shape](../narrative/architecture/corners.md) |
| 0.10.36 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Corners of a shape](../narrative/architecture/corners.md), [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
| 0.2.0 | 2026-12-17 | implemented | #26 | Corners of a closed shape in groups: set_corners (preset, own, join, corner+to, group+finish/value), each group one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group | [Corners of a shape](../narrative/architecture/corners.md), [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
