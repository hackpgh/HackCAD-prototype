---
requirement: R-PRT-003
title: Bed check
status: implemented
version: 0.21.2
date: 2026-12-27
issue: 74
---

# R-PRT-003 — Bed check

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.2 | 2026-12-27 | implemented | #74 | Audit #371: clauses reworded to the code; as built. Built: The bodies that are checked come from the one rule for the process of a body: only printed ones. What is recorded before still holds | [Printers and the bed check](../narrative/architecture/printers.md), [How each body is made](../narrative/architecture/processes.md) |
| 0.20.1 | 2026-12-26 | implemented | #74 | The bodies that are checked come from the one rule for the process of a body: only printed ones. What is recorded before still holds | [Printers and the bed check](../narrative/architecture/printers.md), [How each body is made](../narrative/architecture/processes.md) |
| 0.20.1 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Printers and the bed check](../narrative/architecture/printers.md) |
| 0.2.0 | 2026-12-20 | implemented | #48 | The view bed_check compares every body, as modelled and turned a quarter turn, with the build volume, with the excess per axis and fits if turned (C1 to C3, C7); BedLine checks again after each rebuild and shows the line in the status bar of 3D print projects with Split for printing, Orient (disabled, to come) and red outlines (C4 to C6) | [Printers and the bed check](../narrative/architecture/printers.md) |
