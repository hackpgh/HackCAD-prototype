---
requirement: R-HIST-002
title: Rebuild in the background and drop outdated jobs
status: partial
version: 0.10.15
date: 2026-12-21
issue: 307
---

# R-HIST-002 — Rebuild in the background and drop outdated jobs

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.15 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Rebuilding the model](../narrative/architecture/rebuilding.md) |
| 0.10.11 | 2026-12-16 | partial | #27 | A thread rebuilds; a newer edit stops the job before its next step and drops its result; commands that need a face wait 100 ms and are then refused in words; hc_on_rebuild and hc_wait_rebuild; saving, undo, switching and closing go on. Not fully met: C1, planes of sketches on faces and projected edges still ask for their one body on the caller's thread when the cache does not have it | [Rebuilding the model](../narrative/architecture/rebuilding.md) |
