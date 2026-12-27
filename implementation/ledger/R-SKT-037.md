---
requirement: R-SKT-037
title: Pick a part's named features to project
status: partial
version: 0.17.2
date: 2026-12-26
issue: 364
---

# R-SKT-037 — Pick a part's named features to project

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.17.2 | 2026-12-26 | partial | #364 | The list of parts E1 of the card keeps the width of the card when its names change; before, Qt made it as wide as its longest name for a moment, 20 ms after they changed. The clauses did not change. Still not built: library parts (C1), picking the part in the tree | [Projected edges](../narrative/architecture/projected-edges.md), [Window and projects](../narrative/architecture/window.md) |
| 0.17.2 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Projected edges](../narrative/architecture/projected-edges.md) |
| 0.2.0 | 2026-12-17 | partial | #37 | Project ▸ From part: a card lists a part's named features (holes, slots, patterns and what the maker named, with counts); a tick projects all edges of one as one step and unticking takes them out; the feature is outlined over everything while its row is under the pointer; search above 10 rows; a part with nothing to offer says so. Not built: library parts (C1), picking the part in the tree | [Projected edges](../narrative/architecture/projected-edges.md) |
