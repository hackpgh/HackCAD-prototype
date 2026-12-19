---
requirement: R-SKT-004
title: A 200-entity sketch solves within one frame
status: partial
version: 0.17.1
date: 2026-12-19
issue: 39
---

# R-SKT-004 — A 200-entity sketch solves within one frame

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.17.1 | 2026-12-19 | partial | #39 | CI compares the sketch benchmark's median with the version before (R-APP-909) instead of a recorded baseline. Not met: not measured on the hardware floor (C1) | [Sketch solver](../narrative/architecture/sketch-solver.md), [Automatic builds](../narrative/architecture/ci.md) |
| 0.8.6 | 2026-12-15 | partial | #161 | Times of the benchmark are not judged in the simulator. Not met, as before: no baseline is recorded and CI does not run the comparison (C2); not measured on the hardware floor | [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.8.0 | 2026-12-15 | implemented | #160 | The sketch benchmark judges and records the best of up to 3 batches | [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.2.0 | 2026-12-15 | partial | #13 | The benchmark of 300 drag steps of 200 entities prints median and p95 and fails above 16 ms; tools/benchmarks.py fails a median over 10% above its baseline. Not met: no baseline is recorded and CI does not run the comparison (C2, S3-13); not measured on the hardware floor | [Sketch solver](../narrative/architecture/sketch-solver.md) |
