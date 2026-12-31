---
requirement: R-PRT-008
title: Plate packing by quantity
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 418
---

# R-PRT-008 — Plate packing by quantity

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #418 | Packing places one copy for each placing, and the plates are out of date when a placing changes the quantity | [Orient, supports and packing](../narrative/architecture/print-preparation.md) |
| 0.2.0 | 2026-12-23 | partial | #50 | Pack Auto: MaxRects, 5 mm gaps, by material (and colour on one slot), copies by quantity, larger first, deterministic, too big left off, kept with a fingerprint and dimmed when out of date, one undo step; 100 bodies in 90 ms. C9 (variants) waits for #54 | [Orient, supports and packing](../narrative/architecture/print-preparation.md) |
