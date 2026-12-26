---
requirement: R-DRW-009
title: Hole and thread callouts
status: partial
version: 0.21.0
date: 2026-12-25
issue: 72
---

# R-DRW-009 — Hole and thread callouts

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | partial | #72 | Audit #354: C1 to C5 as built, with symbols from another font where the sheet font lacks them; C6, the callout of a slotted hole, is not built (#344). Built: Callouts written from the hole step (callout_of): count, diameter or thread, depth, counterbore and countersink, with the symbols, whose fonts the PDF embeds; Import model dims places them, also those of threads; simplified threads in views and sections (drawing/threads). TC-1 to TC-3 in hole_table_test | [Drawing sheets](../narrative/architecture/drawings.md) |
| 0.2.0 | 2026-12-25 | implemented | #72 | Callouts written from the hole step (callout_of): count, diameter or thread, depth, counterbore and countersink, with the symbols, whose fonts the PDF embeds; Import model dims places them, also those of threads; simplified threads in views and sections (drawing/threads). TC-1 to TC-3 in hole_table_test | [Drawing sheets](../narrative/architecture/drawings.md) |
