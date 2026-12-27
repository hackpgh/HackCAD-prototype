---
requirement: R-WOOD-003
title: Cut a part from stock
status: implemented
version: 0.21.3
date: 2026-12-27
issue: 75
---

# R-WOOD-003 — Cut a part from stock

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.3 | 2026-12-27 | implemented | #75 | Audit #371: clauses reworded to the code; as built. Built: Cut from stock makes a part from a length and a width dragged or typed on a sheet, or from a length on a board: as thick as the stock really is, marked cut, one undo step, sizes can be formulas, and the step opens again. The part keeps its stock, and its finished size is worked out after later cuts. A part too large for the stock is refused with the size that is exceeded. A glued-up panel (R-WOOD-010) is not limited in width. A part of a stock without grain may lie either way until a direction is picked; clauses without a test are queued as #375 | [Cutting parts from stock](../narrative/architecture/stock-cuts.md) |
| 0.2.0 | 2026-12-26 | implemented | #75 | Cut from stock makes a part from a length and a width dragged or typed on a sheet, or from a length on a board: as thick as the stock really is, marked cut, one undo step, sizes can be formulas, and the step opens again. The part keeps its stock, and its finished size is worked out after later cuts. A part too large for the stock is refused with the size that is exceeded. Glued-up panels, which are not limited in width, come with R-WOOD-010 | [Cutting parts from stock](../narrative/architecture/stock-cuts.md) |
