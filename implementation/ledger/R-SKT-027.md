---
requirement: R-SKT-027
title: Projected geometry outlives its source
status: implemented
version: 0.10.9
date: 2026-12-16
issue: 28
---

# R-SKT-027 — Projected geometry outlives its source

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.9 | 2026-12-16 | implemented | #28 | A source that is only likely is marked and offered, and the edge keeps its place until somebody accepts it. The repair card does the same as the menu: another source, or keep its shape | [Projected edges](../narrative/architecture/projected-edges.md), [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.10.9 | 2026-12-16 | implemented | #20 | A projected edge whose source is gone, divided or of another kind stays where it was, in grey dashes with a broken link, and the hint bar counts such edges. It is linked again when the source is back. A right-click offers Pick a new source, which keeps the rules, and Break link, which makes an ordinary shape that is locked in place. Rules that cannot follow a source stay, and the sketch shows the conflict | [Projected edges](../narrative/architecture/projected-edges.md), [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
