---
requirement: R-APP-909
title: Speed is measured on every change
status: implemented
version: 0.17.1
date: 2026-12-28
issue: 368
---

# R-APP-909 — Speed is measured on every change

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.17.1 | 2026-12-28 | implemented | #368 | Code unchanged. Tests with a time limit judge the shortest of a few runs against the limit of the requirement (timing::best_within), and tests wait for the thing itself and not for a fixed time (tests/shell/waiting.h) | [Build and libraries](../narrative/architecture/build.md) |
| 0.17.1 | 2026-12-19 | implemented | #39 | Three benchmark programs write median, 95th percentile and a budget scaled to the computer; the CI job benchmarks builds this version and the one before (merge base, or the commit before a push to main) on one Linux runner, fails a case over its budget or more than 10% slower in two runs in a row, and shows the table on the run's page. The trial with a 5 ms sleep failed on a Mac; on GitHub not run yet | [Automatic builds](../narrative/architecture/ci.md), [Build and libraries](../narrative/architecture/build.md) |
