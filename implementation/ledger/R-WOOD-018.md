---
requirement: R-WOOD-018
title: Sheet layout
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 418
---

# R-WOOD-018 — Sheet layout

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #418 | Each placing of a part gets its own place on a sheet, and a layout made before is out of date when only a placing changes the number of boards; drawn parts that are not placed are named in the panel, not on the printed layout | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
| 0.2.0 | 2026-12-27 | implemented | #81 | Built: the tab Sheet layout arranges the parts on sheets with the kerf of the saw and the grain, with cuts that go right across, the first three numbered; worked out in the background and can be cancelled; printed or saved as a PDF. A good layout, not proven to be the best; nothing was cut by it | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
