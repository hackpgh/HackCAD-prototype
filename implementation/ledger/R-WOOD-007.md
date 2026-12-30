---
requirement: R-WOOD-007
title: Point out parts that a joint made longer
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-WOOD-007 — Point out parts that a joint made longer

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md), [Joinery](../narrative/architecture/joinery.md) |
| 0.21.3 | 2026-12-27 | implemented | #81 | The row of the cut list shows the note and the full length to cut of a part that a joint made longer, on the screen, on paper and in the CSV file; with this all clauses are built | [Cut list, lumber order and sheet layout](../narrative/architecture/cut-list.md), [Joinery](../narrative/architecture/joinery.md) |
| 0.21.3 | 2026-12-27 | partial | #76 | Audit #371: the wording of the note reworded to the code; as built. Built: C1 and C2 are built: each joint reports the parts that got longer with the amount at each end, and the panel and the view point them out until the next action. The note and the full length to cut of C3 and C4 are worked out in the core views joints and stock_cuts, but the row of the cut list that shows them comes with the cut list (#81) | [Joinery](../narrative/architecture/joinery.md) |
| 0.2.0 | 2026-12-26 | partial | #76 | C1 and C2 are built: each joint reports the parts that got longer with the amount at each end, and the panel and the view point them out until the next action. The note and the full length to cut of C3 and C4 are worked out in the core views joints and stock_cuts, but the row of the cut list that shows them comes with the cut list (#81) | [Joinery](../narrative/architecture/joinery.md) |
