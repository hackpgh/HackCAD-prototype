---
requirement: R-SKT-023
title: A clash is explained before anything changes
status: implemented
version: 0.10.8
date: 2026-12-16
issue: 177
---

# R-SKT-023 — A clash is explained before anything changes

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.8 | 2026-12-16 | implemented | #177 | A clash in a large, nearly fully defined sketch is found with about a seventh of the solves: of 440 random wishes in sketches of 200 shapes the clashes took 44 s instead of 285 s, the slowest 4.7 s instead of 22.3 s. A fight counts only after a thorough solve, and one wish that fits is no longer refused. Not met from #177: 21 clashes still take more than 0.5 s while the window waits; the card does not come at once with the first way out | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.10.8 | 2026-12-16 | implemented | #24 | A rule or a size that cannot hold waits, and the card says in one sentence which rules clash. TC-3 now types the width with the Dimension tool | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.10.8 | 2026-12-16 | implemented | #19 | A rule or a size that cannot hold beside the others is not refused any more: it waits, the sketch stays as it was, and a card beside the red items says in one sentence which rules clash, with both sizes. The fewest rules are named, also in a sketch of 200 shapes. Esc keeps the old. TC-3 gives the width through the rules of the shell, because the tool that types a dimension comes with issue 24 | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
