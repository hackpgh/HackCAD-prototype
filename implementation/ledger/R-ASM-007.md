---
requirement: R-ASM-007
title: An inserted mount is its own step
status: implemented
version: 0.2.0
date: 2026-12-28
issue: 103
---

# R-ASM-007 — An inserted mount is its own step

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-28 | implemented | #103 | Part + mount puts the holes and what holds the part into the host as one step of its own, which follows the part, is switched off when the part is deleted and says why it fails. The gear motor N20 is the first part with a mount. | [Inserting library parts](../narrative/architecture/inserting-parts.md) |
