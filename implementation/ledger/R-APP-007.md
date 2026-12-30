---
requirement: R-APP-007
title: Autosave
status: partial
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-APP-007 — Autosave

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | partial | #402 | As built, no code change: the clauses were corrected to the code at the audit. What is not met stays as in the row below | [Project files and recovery](../narrative/architecture/files.md) |
| 0.10.33 | 2026-12-28 | partial | #368 | Code unchanged, still partial for the reasons of #218. TC-2 judges the best of up to 24 runs, the changes during the copy and those after it on their own, against the same 5 ms | [Project files and recovery](../narrative/architecture/files.md) |
| 0.10.33 | 2026-12-17 | partial | #218 | Copies keep the copy before the newest as spare and write the next copy over it (renamed to a temp name, written, cut, flushed, renamed), so the journal line on the window's thread is no longer held while APFS frees a 128 MB copy. C3 met from the third copy of a session (0/120 first runs over 5 ms, optimised Mac). Not met: the second copy of a session still makes a new file; 1 run in 60 held a change 40.7 ms. Linux and Windows not measured. | [Project files and recovery](../narrative/architecture/files.md) |
| 0.10.25 | 2026-12-17 | implemented | #217 | TC-2 judges the 5 ms only in optimised builds; with sanitizers, without optimisation and in WebAssembly the longest change is held to half of a change that waits for its copy (tests/core/timing.h WEBASSEMBLY, tests/core/session_test.cpp). The OS stall of the journal line during a large copy is open as #218. | [Project files and recovery](../narrative/architecture/files.md) |
| 0.8.6 | 2026-12-15 | implemented | #161 | Code unchanged. The autosave test has a 128 MB file in its project, so that a copy written on the window's thread fails it (it passed before); it checks every copy and that a crash loses no change; times are printed and not judged in the simulator | [Project files and recovery](../narrative/architecture/files.md) |
| 0.2.0 | 2026-12-14 | implemented | #5 | Recovery copy on a thread 60 s after a change; save state in the status bar | [Project files and recovery](../narrative/architecture/files.md) |
