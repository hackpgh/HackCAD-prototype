---
requirement: R-APP-008
title: Crash recovery by replay
status: implemented
version: 0.4.2
date: 2026-12-15
issue: 168
---

# R-APP-008 — Crash recovery by replay

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.4.2 | 2026-12-15 | implemented | #168 | Audit (#168): C4, C7 and C8 hold: several projects are offered one after the other, the reason is given when nothing can be restored, and Discard replaces Open last saved version for an unsaved project (recovery_test) | [Window and projects](../narrative/architecture/window.md), [Project files and recovery](../narrative/architecture/files.md) |
| 0.2.0 | 2026-12-14 | implemented | #5 | Journal of every change, restoring by replay, and the question after a crash | [Project files and recovery](../narrative/architecture/files.md) |
