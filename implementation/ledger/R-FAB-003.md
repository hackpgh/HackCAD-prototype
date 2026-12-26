---
requirement: R-FAB-003
title: Export by process
status: partial
version: 0.2.0
date: 2026-12-26
issue: 74
---

# R-FAB-003 — Export by process

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-26 | partial | #74 | Export by process writes a folder for each process into one with the project's name: laser a DXF for each stock, print one 3MF, cnc a STEP file for each part. A window shows all groups with bodies and files first; a group that fails keeps its reason and the others are written; a folder that is there is asked about, and only files of the same names are replaced; everything is made in memory before the first file. Not met yet (C3): the files of cut (#81, #82), cast (#88) and electronics (#120), whose groups are listed with nothing to write yet | [How each body is made](../narrative/architecture/processes.md), [Export](../narrative/architecture/export.md) |
