---
requirement: R-APP-906
title: Tutorial steps run as scripts in the real window
status: partial
version: 0.5.0
date: 2026-12-14
issue: 10
---

# R-APP-906 — Tutorial steps run as scripts in the real window

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.5.0 | 2026-12-14 | partial | #10 | Driver that clicks, types and chooses on named controls and reads results only with hc_query through Project::query; one ctest case per step; waits for Project::rebuilt with a 30 s limit; failures name tutorial, step, control, expected and actual; later steps open the saved result or replay. Step 1 of S2, S7 and S8 and a two-step sample are scripted. Not met: C6 is not yet shown on Linux and Windows | [Tutorial steps as tests](../narrative/architecture/acceptance.md) |
