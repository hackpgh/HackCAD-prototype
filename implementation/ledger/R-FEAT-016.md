---
requirement: R-FEAT-016
title: Make holes by screw or insert
status: partial
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-FEAT-016 — Make holes by screw or insert

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | partial | #402 | As built, no code change: the clauses were corrected to the code at the audit. What is not met stays as in the row below | [Holes and threads](../narrative/architecture/holes.md) |
| 0.14.3 | 2026-12-28 | partial | #86 | The sizes of the screws come from the data file with their sources, up to M12 and 1/2 in, and can be typed over; not yet: a slot along a line or an edge (C6) | [Holes and threads](../narrative/architecture/holes.md) |
| 0.14.3 | 2026-12-18 | partial | #42 | Hole tool (HoleMode, HolePanel) and step hole: Simple, Counterbore, Countersink, Tapped, Heat-set insert and Slot from a library of metric, inch and insert sizes, or Custom; Through or a depth, drill tips, several holes per step placed by clicking a flat face with X and Y, a live ghost that is red when a hole misses and amber when it breaks through; refusals (C9). Not yet: sketch points and Centred on in the panel (C5), a line or edge as a slot direction (C6), patterning from a part (SCR-MODEL-08 E8). | [Holes and threads](../narrative/architecture/holes.md) |
