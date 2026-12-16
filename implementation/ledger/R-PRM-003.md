---
requirement: R-PRM-003
title: Values follow each other, and loops are refused
status: implemented
version: 0.8.6
date: 2026-12-16
issue: 27
---

# R-PRM-003 — Values follow each other, and loops are refused

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.6 | 2026-12-16 | implemented | #27 | C5 holds now: the evaluator builds only the features whose values a parameter changes and takes the others from its cache (TC-3 counts both) | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.8.6 | 2026-12-15 | partial | #161 | Times of the speed test are not judged in the simulator. Not met, as before: C5, there is no evaluator with a cache that rebuilds from the first changed feature on | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.8.1 | 2026-12-15 | implemented | #160 | The 500-parameter speed test judges the best of up to 5 batches and shows that a slowed evaluation fails | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.8.1 | 2026-12-15 | partial | #159 | Chains of parameters of any length are worked out with a list instead of recursion; a loop of more than 20 names is named in short. Not met, as before: C5, there is no evaluator with a cache that rebuilds from the first changed feature on | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.2.0 | 2026-12-15 | partial | #21 | Evaluation in the order of uses, only what a change reaches, loops refused by name, a value that breaks a feature is kept. Not met: C5, there is no evaluator with a cache that rebuilds from the first changed feature on; TC-3 checks which features are replaced and TC-4 uses an extrude in place of a shell | [Parameters and formulas](../narrative/architecture/parameters.md) |
