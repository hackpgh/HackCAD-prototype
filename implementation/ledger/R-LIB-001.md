---
requirement: R-LIB-001
title: Store library parts as data only
status: implemented
version: 0.20.11
date: 2026-12-21
issue: 55
---

# R-LIB-001 — Store library parts as data only

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.11 | 2026-12-21 | implemented | #55 | Library parts are JSON files read by library::read_part(): limits first (20 MB, 2,000 steps, 10,000 sizes), every fault refused with its reason, scripts, links and unknown entries refused, nothing run or followed; the source or 'Source not stated'; library::keep() puts the part's file into the project as library/<ID>.json and kept() reads it back (no command calls keep() until placing, #56); every size of every built-in part is built in library_tests (core/library) | [Library parts and the Library rail](../narrative/architecture/library.md) |
