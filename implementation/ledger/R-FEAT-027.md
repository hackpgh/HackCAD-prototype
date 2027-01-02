---
requirement: R-FEAT-027
title: Put a drawing on a face at an exact size
status: implemented
version: 0.21.4
date: 2027-01-02
issue: 445
---

# R-FEAT-027 — Put a drawing on a face at an exact size

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2027-01-02 | implemented | #445 | hidden things of DXF files and style sheets in other files are named; !important has its priority | [Decoration and inlay](../narrative/architecture/decoration.md) |
| 0.21.4 | 2026-12-31 | implemented | #100 | Corrected after a second review: SVG colours are compared by value, and colours, style rules and damaged paths that are not understood are named; some rarer cases are still silent (#445) | [Decoration and inlay](../narrative/architecture/decoration.md) |
| 0.21.4 | 2026-12-31 | implemented | #100 | What a drawing file has and HackCAD does not read is named by kind and count under the width; SOLID and TRACE of a DXF file and dots of an SVG file are read, fully transparent shapes are left out | [Decoration and inlay](../narrative/architecture/decoration.md) |
| 0.21.4 | 2026-12-30 | implemented | #381 | Corrected: every number of a curve is checked, also control points and weights, so that an accepted drawing can be read again; style sheets, attributes and copies in an SVG file count towards one limit | [Decoration and inlay](../narrative/architecture/decoration.md) |
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: the clauses were corrected to the code at the audit | [Decoration and inlay](../narrative/architecture/decoration.md) |
| 0.2.0 | 2026-12-27 | implemented | #80 | Built: SVG and DXF files are read into exact curves on another thread, placed at their size or a typed width, open ends counted and ringed, gaps up to 0.01 mm closed on request, kept in the project; text, pictures, clip paths, masks and patterns are left out | [Decoration and inlay](../narrative/architecture/decoration.md) |
