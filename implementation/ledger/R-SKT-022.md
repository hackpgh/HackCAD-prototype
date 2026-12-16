---
requirement: R-SKT-022
title: Lock position in one step
status: implemented
version: 0.2.0
date: 2026-12-16
issue: 20
---

# R-SKT-022 — Lock position in one step

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-16 | implemented | #20 | The row names the projected item: Position is locked to Motor hole 1. With this, C6 and TC-3 are met; the rest as before | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.2.0 | 2026-12-16 | partial | #18 | Lock position in the right-click menu pins a shape, or the whole sketch, to the origin or a selected projected point, in one row of the rule list and one undo, and is grey with "Already in place" when nothing can move. Not met: the name of the projected item in C6 and TC-3, because projected geometry has no part names yet | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
