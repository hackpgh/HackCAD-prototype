---
requirement: R-FAB-003
title: Export by process
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 418
---

# R-FAB-003 — Export by process

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #418 | The groups count the parts as they are placed, the laser file has that many outlines, and the window names the drawn parts that are not placed; the CNC keeps one STEP file for each part | [How each body is made](../narrative/architecture/processes.md) |
| 0.21.4 | 2026-12-30 | partial | #402 | As built, no code change: the clauses were corrected to the code at the audit. What is not met stays as in the row below | [How each body is made](../narrative/architecture/processes.md), [Printed plans](../narrative/architecture/plans.md) |
| 0.21.3 | 2026-12-28 | partial | #82 | The folder cut has the cut list and the plans, with the paper, sheets and order that the project keeps. Not met yet (C3): the files of cast (#88) and electronics (#120), whose groups are listed with nothing to write yet; clauses without a test are queued as #375 | [How each body is made](../narrative/architecture/processes.md), [Printed plans](../narrative/architecture/plans.md) |
| 0.21.3 | 2026-12-27 | partial | #74 | Audit #371: clauses reworded to the code; as built. Built: Export by process writes a folder for each process into one with the project's name: laser a DXF for each stock, print one 3MF, cnc a STEP file for each part. A window shows all groups with bodies and files first; a group that fails keeps its reason and the others are written; a folder that is there is asked about, and only files of the same names are replaced; everything is made in memory before the first file. A laser file is named after the stock or the measured thickness; folder, quality and slicer come from the project; clauses without a test are queued as #375. Not met yet (C3): the files of cut (#81, #82), cast (#88) and electronics (#120), whose groups are listed with nothing to write yet | [How each body is made](../narrative/architecture/processes.md), [Export](../narrative/architecture/export.md) |
| 0.2.0 | 2026-12-26 | partial | #74 | Export by process writes a folder for each process into one with the project's name: laser a DXF for each stock, print one 3MF, cnc a STEP file for each part. A window shows all groups with bodies and files first; a group that fails keeps its reason and the others are written; a folder that is there is asked about, and only files of the same names are replaced; everything is made in memory before the first file. Not met yet (C3): the files of cut (#81, #82), cast (#88) and electronics (#120), whose groups are listed with nothing to write yet | [How each body is made](../narrative/architecture/processes.md), [Export](../narrative/architecture/export.md) |
