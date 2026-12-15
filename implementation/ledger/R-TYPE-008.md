---
requirement: R-TYPE-008
title: Command search
status: partial
version: 0.7.1
date: 2026-12-14
issue: 150
---

# R-TYPE-008 — Command search

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.7.1 | 2026-12-14 | partial | #150 | Each key updates the results in about 2 to 15 ms, the first key of the window included; itIsFast waits for the window and the search to be shown, judges the best of three times per text, logs every time and notices a search slowed on purpose. Not met: help topics and library items (C2), because there are none yet | [Window and projects](../narrative/architecture/window.md) |
| 0.2.0 | 2026-12-14 | partial | #9 | Command search with Ctrl/Cmd+K or the search field: all tools of all types with other names, shelves and settings, ranked, with keys, the last five tools, and what has to be selected; running a tool never changes the type. Not met: help topics and library items (C2), because there are none yet | [Window and projects](../narrative/architecture/window.md) |
