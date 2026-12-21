---
requirement: R-SKT-023
title: A clash is explained before anything changes
status: implemented
version: 0.14.7
date: 2026-12-21
issue: 307
---

# R-SKT-023 — A clash is explained before anything changes

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.14.7 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Dimensions of a sketch](../narrative/architecture/dimensions.md) |
| 0.10.29 | 2026-12-18 | implemented | #239 | TC-3 adds the clashing width as a rule, since the Dimension tool places a decided width as a reference (#239) | [Dimensions of a sketch](../narrative/architecture/dimensions.md) |
| 0.10.29 | 2026-12-17 | partial | #191 | clash_wishes.cards_in_time and sketch_clash_wishes multiply the limits of C8 by how many times slower the computer runs a fixed piece of work that uses no code of HackCAD (timing::slower(), at least 1), so a slower machine is judged by the same measure and a slower core still fails; the mean counts every card; a known slow card fails over 3 s unless it was over them before (10/14); times are not judged in the iPadOS simulator. C8 partial as before: 10/14, the frame, takes 4.7 s | [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
| 0.10.27 | 2026-12-17 | partial | #191 | The time of C8 is tested in ctest: clash_wishes.cards_in_time over the first four wishes of each sketch (27 clashes, mean 68 ms) holds the mean under 0.2 s and fails on a card over 1 s that is not one of the 8 known slow ones, listed by name in wishes::SLOW and printed; clash_wishes.all_440 does the same for all 440 when HACKCAD_LONG_TESTS=1 is set (mean 83 ms). C8 partial as before: 10/14, the frame, takes 4.7 s | [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
| 0.10.26 | 2026-12-17 | partial | #177 | The card opens with its first way out and the other ways are looked for beside the window (a LatestJob reading an apart view on its own copy of the model); Keep new, Esc or a change cancels the search, and the ways are the same in the same order for all 440 wishes. C8 partial: the card with its first way takes 20 ms at the median, 83 ms on average, 8 of 261 clashes over 0.5 s and the slowest 4.7 s, spent in the whole solve before any way | [Window and projects](../narrative/architecture/window.md) |
| 0.10.8 | 2026-12-16 | implemented | #177 | A clash in a large, nearly fully defined sketch is found with about a seventh of the solves: of 440 random wishes in sketches of 200 shapes the clashes took 44 s instead of 285 s, the slowest 4.7 s instead of 22.3 s. A fight counts only after a thorough solve, and one wish that fits is no longer refused. Not met from #177: 21 clashes still take more than 0.5 s while the window waits; the card does not come at once with the first way out | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.10.8 | 2026-12-16 | implemented | #24 | A rule or a size that cannot hold waits, and the card says in one sentence which rules clash. TC-3 now types the width with the Dimension tool | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.10.8 | 2026-12-16 | implemented | #19 | A rule or a size that cannot hold beside the others is not refused any more: it waits, the sketch stays as it was, and a card beside the red items says in one sentence which rules clash, with both sizes. The fewest rules are named, also in a sketch of 200 shapes. Esc keeps the old. TC-3 gives the width through the rules of the shell, because the tool that types a dimension comes with issue 24 | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
