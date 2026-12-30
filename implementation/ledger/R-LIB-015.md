---
requirement: R-LIB-015
title: Repeat an inserted part together with its holes
status: implemented
version: 0.21.0
date: 2026-12-30
issue: 409
---

# R-LIB-015 — Repeat an inserted part together with its holes

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-30 | implemented | #409 | Parts that differ in a setting that shapes the part itself, such as two lengths, are lines of their own in the parts list, compared by value; the depth of screw holes in the host does not separate lines; a line gives what was changed from the size; the same for the copies of patterns, mirrors and unlinked mirrors (C6, C7, TC-4) | [Inserting library parts](../narrative/architecture/inserting-parts.md) |
| 0.21.0 | 2026-12-30 | implemented | #347 | A mirrored part keeps its holes and its count when Keep linked is switched off, until the copy is deleted; it stays as it is when the original moves, changes its mode or is deleted, also after the project is opened again (C5, TC-3); a pattern or mirror of it cuts and counts too | [Inserting library parts](../narrative/architecture/inserting-parts.md), [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
| 0.21.0 | 2026-12-25 | partial | #66 | Audit #354: C1 to C4 as built; C5, keeping the holes and the count when Keep linked is switched off, is not built (#347). Built: A pattern or mirror of an inserted part repeats its holes in its host and in every body a copy touches, follows count and spacing, leaves out copies that are switched off, and every copy counts in the parts list | [Inserting library parts](../narrative/architecture/inserting-parts.md), [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
| 0.2.0 | 2026-12-25 | implemented | #66 | A pattern or mirror of an inserted part repeats its holes in its host and in every body a copy touches, follows count and spacing, leaves out copies that are switched off, and every copy counts in the parts list | [Inserting library parts](../narrative/architecture/inserting-parts.md), [Patterns, mirror and combine](../narrative/architecture/patterns.md) |
