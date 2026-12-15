---
requirement: R-APP-007
title: Autosave
status: implemented
version: 0.8.6
date: 2026-12-15
issue: 161
---

# R-APP-007 — Autosave

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.6 | 2026-12-15 | implemented | #161 | Code unchanged. The autosave test has a 128 MB file in its project, so that a copy written on the window's thread fails it (it passed before); it checks every copy and that a crash loses no change; times are printed and not judged in the simulator | [Project files and recovery](../narrative/architecture/files.md) |
| 0.2.0 | 2026-12-14 | implemented | #5 | Recovery copy on a thread 60 s after a change; save state in the status bar | [Project files and recovery](../narrative/architecture/files.md) |
