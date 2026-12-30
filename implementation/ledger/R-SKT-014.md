---
requirement: R-SKT-014
title: Mirrored and patterned shapes follow the original
status: implemented
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-SKT-014 — Mirrored and patterned shapes follow the original

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | implemented | #402 | As built, no code change: C4 also refuses a pattern of more than 1000 places or with more than 10 000 copied lines and curves; the screen items are cited | [Patterns in a sketch](../narrative/architecture/sketch-patterns.md), [Changing a sketch](../narrative/architecture/sketch-editing.md) |
| 0.9.3 | 2026-12-28 | implemented | #166 | Sketch pattern in a row, a grid or around a point (C2 to C4), its copies follow and are never free (C5, C6), × n with parameters (C7), Break link (C8); the copies are laid after each solve and are no unknowns of the solver. Mirror as before. Text and copies cannot be repeated | [Patterns in a sketch](../narrative/architecture/sketch-patterns.md), [Changing a sketch](../narrative/architecture/sketch-editing.md) |
| 0.9.3 | 2026-12-15 | partial | #16 | Mirror across a line with symmetric rules (C1, C9; C5 and C6 for a mirror). Not met: linear and circular patterns, their counts and Break link (C2 to C4, C7, C8); Sketch pattern stays disabled and says so | [Changing a sketch](../narrative/architecture/sketch-editing.md) |
