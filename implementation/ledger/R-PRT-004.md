---
requirement: R-PRT-004
title: Filament slot per body and face
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 52
---

# R-PRT-004 — Filament slot per body and face

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #52 | Audit #354: C3 and C6 as built: notes on the Print tab for a face that is gone; drop with Shift for a face. Built: V1: the slots of bodies and faces reach the 3MF export (#52), as the extruder of an object and paint on its triangles; STL still carries none | [Colours and filaments](../narrative/architecture/print-colours.md), [Export](../narrative/architecture/export.md) |
| 0.2.0 | 2026-12-23 | implemented | #52 | V1: the slots of bodies and faces reach the 3MF export (#52), as the extruder of an object and paint on its triangles; STL still carries none | [Colours and filaments](../narrative/architecture/print-colours.md), [Export](../narrative/architecture/export.md) |
| 0.2.0 | 2026-12-23 | partial | #49 | A slot per body (default 1) and per face, kept by the face's persistent name through rebuilds, a slot the printer lacks kept and reported (C1 to C4, C7); the Print tab draws bodies and faces in their slots' colours and assigns by drag (Shift for a face), right-click menu and keys 1 to 9 in the Bodies list, each one step of undo (C5, C6). V1 waits for the 3MF export (#52): STL carries no colour | [Colours and filaments](../narrative/architecture/print-colours.md) |
