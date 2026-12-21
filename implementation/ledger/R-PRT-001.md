---
requirement: R-PRT-001
title: Printer profiles and the two that ship
status: implemented
version: 0.20.1
date: 2026-12-21
issue: 307
---

# R-PRT-001 — Printer profiles and the two that ship

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.1 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Printers and the bed check](../narrative/architecture/printers.md) |
| 0.2.0 | 2026-12-20 | implemented | #48 | Profiles in three layers (shipped, space, member), the Prusa MK4 and the Bambu P1S + AMS shipped with a source for each number, faulty files named and skipped (C1 to C4, C7); the printer picker DLG-PRINT-01 lists them and chooses one as a step of undo, kept in the file (C5, C6). TC-M1 is manual | [Printers and the bed check](../narrative/architecture/printers.md) |
