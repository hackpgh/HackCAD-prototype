---
requirement: R-HIST-010
title: Explain a failed step and offer fixes that work
status: partial
version: 0.21.4
date: 2026-12-30
issue: 402
---

# R-HIST-010 — Explain a failed step and offer fixes that work

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.4 | 2026-12-30 | partial | #402 | As built: the failed-step card offers the largest size that builds (fillet, chamfer, shell wall) and Edit opens the step. Not met: C2 for other sizes, which are not searched, and by 8 tries in 2 s (it halves for up to 0.9 s); C3 rounds to 0.5 mm or 1/32 in, not to the display precision; C5, no chamfer in place of a fillet | [The history of a part](../narrative/architecture/history.md), [Names of faces and edges](../narrative/architecture/naming.md), [The hint bar and the error coach](../narrative/architecture/hints-and-coach.md) |
| 0.2.0 | 2026-12-17 | partial | #32 | Suppress in the card of a failed step switches it off and builds the later steps. Not met: C2 and C3, no search for a working value; C5, no chamfer in place of a fillet; C4 offers no working value and Edit stays disabled | [The history of a part](../narrative/architecture/history.md), [Names of faces and edges](../narrative/architecture/naming.md) |
