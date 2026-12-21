---
requirement: R-HIST-014
title: List the steps built on an open sketch
status: implemented
version: 0.17.2
date: 2026-12-21
issue: 307
---

# R-HIST-014 — List the steps built on an open sketch

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.17.2 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [The history of a part](../narrative/architecture/history.md) |
| 0.14.11 | 2026-12-18 | implemented | #34 | UsedByStrip under the toolbar while an open sketch has steps built on it, directly or through others (from the needs of the view history), one chip per step in build order; a failed step's chip is red with a triangle and the reason after the chips, a step not built grey, each chip turns a wheel while the model is built; chips that do not fit are behind '+n' whose menu lists them. A chip finishes the sketch, opens the step's panel and opens the sketch again when the panel closes (as-built CR-1). Sketch changes are never refused. No Fix on a red chip yet (SCR-MODEL-04 I4). Tests use a Pattern and a pocket where the test cases name Shell. All clauses met as corrected. | [The history of a part](../narrative/architecture/history.md) |
