---
requirement: R-DRW-008
title: Hole table
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-DRW-008 — Hole table

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.21.1 | 2026-12-28 | implemented | #86 | A blind tapped hole gives the depth of its thread | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.21.1 | 2026-12-25 | implemented | #72 | Audit #354: C1 to C6 and C8 as built; the refusal of C8 has no test yet (#360). Built: Hole tables: holes_of reads the holes off the round walls of the bodies (kernel/bores) and names them from their hole steps; add_hole_table lists those that face a flat view with tag, X, Y, size and depth; a table remembers its tags, so a hole that moves keeps its tag and a tag is not given twice; measured from the lower left corner or a picked point; the tool Hole table in the window, dragging, rows and holes that light up, Tab; also in the PDF. TC-1 and TC-2 in hole_table_test, TC-3 in sheet_holes_test | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-25 | implemented | #72 | Hole tables: holes_of reads the holes off the round walls of the bodies (kernel/bores) and names them from their hole steps; add_hole_table lists those that face a flat view with tag, X, Y, size and depth; a table remembers its tags, so a hole that moves keeps its tag and a tag is not given twice; measured from the lower left corner or a picked point; the tool Hole table in the window, dragging, rows and holes that light up, Tab; also in the PDF. TC-1 and TC-2 in hole_table_test, TC-3 in sheet_holes_test | [Drawing sheets](../narrative/architecture/drawings.md) |
