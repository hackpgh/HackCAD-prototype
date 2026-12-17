---
requirement: R-PRM-001
title: Names, values and formulas
status: implemented
version: 0.10.35
date: 2026-12-17
issue: 29
---

# R-PRM-001 — Names, values and formulas

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.35 | 2026-12-17 | implemented | #29 | A fraction with a unit, 1/2 in or -3/8 in, is one number in params/expression.cpp; with spaces round the stroke it is a division and refused | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.8.1 | 2026-12-15 | implemented | #159 | Formulas of any length are read without using up the stack: signs are a loop, and more than 100 brackets inside each other or signs in a row are refused with the place; tests run on a thread with a 512 KB stack | [Parameters and formulas](../narrative/architecture/parameters.md) |
| 0.2.0 | 2026-12-15 | implemented | #21 | Formula reader and evaluator in the core, names, kinds, fractions, mistakes with their position; commands add_parameter and edit_parameter; a refused formula leaves the former value in force; parameters kept in the project file | [Parameters and formulas](../narrative/architecture/parameters.md) |
