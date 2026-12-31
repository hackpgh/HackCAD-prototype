---
requirement: R-PRT-005
title: Filament list with grams
status: implemented
version: 0.2.0
date: 2026-12-30
issue: 418
---

# R-PRT-005 — Filament list with grams

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-30 | implemented | #418 | The quantity of a printed body starts with the number of its placings, at least one, and counts in the grams; a number that the member chose stays, and the panel says how many Assembly needs | [Colours and filaments](../narrative/architecture/print-colours.md) |
| 0.2.0 | 2026-12-23 | partial | #49 | Filaments list with a row per slot, material and colour chosen in the row, white PLA by default (C1); five materials with densities (C2); grams as skin plus 15 % infill times density and quantity, a body wholly in its slot (C3, C4); about 34 g / under 1 g (C5); the amber one-colour note (C6). Densities are the requirement's starting values, not yet checked against data sheets | [Colours and filaments](../narrative/architecture/print-colours.md) |
