---
requirement: R-ELEC-020
title: Link a KiCad board
status: implemented
version: 0.2.0
date: 2027-01-01
issue: 117
---

# R-ELEC-020 — Link a KiCad board

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2027-01-01 | implemented | #117 | Compared with 39 demo boards that KiCad itself saved: outline, holes, pads and sides agree, turns of pads and 3D models are confirmed; files up to 20 million entries are read, KISYS3DMOD is known, and missing 3D models come last in the list so that they hide nothing else | [Boards linked from KiCad](../narrative/architecture/kicad-link.md), [Circuit boards](../narrative/architecture/circuit-boards.md) |
| 0.2.0 | 2026-12-31 | implemented | #117 | A .kicad_pcb file of KiCad 9 or 10, or a STEP export, becomes a read-only board with its holes, parts, 3D models and ports; what is not taken over is named with its place; not tried with a file saved by KiCad | [Boards linked from KiCad](../narrative/architecture/kicad-link.md), [Circuit boards](../narrative/architecture/circuit-boards.md) |
