---
requirement: R-HIST-001
title: Rebuild from the first changed step, reusing cached results
status: partial
version: 0.10.11
date: 2026-12-16
issue: 27
---

# R-HIST-001 — Rebuild from the first changed step, reusing cached results

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.11 | 2026-12-16 | partial | #27 | Steps are pure functions with a version, kept under a SHA-256 key in one cache for the app, up to 512 MB, failures too; only changed steps are computed. Not shown met: C8 on the hardware floor, about 0.76 s for 50 steps on a fast Mac. C1: no naming map until #28. C4 is tested, but no command suppresses a step yet | [Rebuilding the model](../narrative/architecture/rebuilding.md) |
