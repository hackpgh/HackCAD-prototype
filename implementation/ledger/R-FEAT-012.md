---
requirement: R-FEAT-012
title: Blend corners smoothly
status: implemented
version: 0.14.4
date: 2026-12-21
issue: 307
---

# R-FEAT-012 — Blend corners smoothly

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.14.4 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Fillets and chamfers](../narrative/architecture/rounds.md) |
| 0.2.0 | 2026-12-18 | implemented | #40 | Corners Standard (one radius after the other, largest first) or Smooth blend (one operation, blend_failed with 'Use standard corners.'); a size too large names the edge, the size and the room beside it and offers half of it; the edges and ghost turn red and Enter does nothing. | [Fillets and chamfers](../narrative/architecture/rounds.md) |
