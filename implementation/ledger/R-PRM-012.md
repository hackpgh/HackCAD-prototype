---
requirement: R-PRM-012
title: A condition switches a feature on and off
status: implemented
version: 0.2.0
date: 2026-12-20
issue: 46
---

# R-PRM-012 — A condition switches a feature on and off

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-20 | implemented | #46 | A feature keeps an optional condition (a yes/no parameter and yes or no); the plan passes it over as suppressed while it is not met, later steps that need it are not built because it is off, without error; suppressed by hand stays off; a condition is a use, and a replaced parameter moves, removes or suppresses it | [Conditions on features](../narrative/architecture/conditions.md) |
