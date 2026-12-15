---
requirement: R-PRM-003
title: Values follow each other, and loops are refused
status: partial
version: 0.2.0
date: 2026-12-15
issue: 21
---

# R-PRM-003 — Values follow each other, and loops are refused

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-15 | partial | #21 | Evaluation in the order of uses, only what a change reaches, loops refused by name, a value that breaks a feature is kept. Not met: C5, there is no evaluator with a cache that rebuilds from the first changed feature on; TC-3 checks which features are replaced and TC-4 uses an extrude in place of a shell | [Parameters and formulas](../narrative/architecture/parameters.md) |
