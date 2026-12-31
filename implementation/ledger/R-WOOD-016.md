---
requirement: R-WOOD-016
title: Cut list
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 418
---

# R-WOOD-016 — Cut list

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #418 | The quantity of a row counts each part as often as it is placed in Assembly, by the count of the parts list, and once while nothing is placed; drawn parts that are not placed are named below the list | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md), [Bill of materials](../narrative/architecture/bill-of-materials.md) |
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
| 0.21.3 | 2026-12-27 | implemented | #81 | Built: the tool Cut list opens a panel below the view with the parts by stock, their quantity, sizes, grain and notes and what to buy of each stock; Rough sizes; Save CSV and Print or PDF. It is worked out in the background from the model each time. Parts made another way, such as an inlay insert, are named and not listed. Not compared with a list used in the shop | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md) |
