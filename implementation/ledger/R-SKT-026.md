---
requirement: R-SKT-026
title: Project edges and faces into a sketch, linked
status: implemented
version: 0.10.9
date: 2027-01-02
issue: 428
---

# R-SKT-026 — Project edges and faces into a sketch, linked

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.10.9 | 2027-01-02 | implemented | #428 | Projected edges are worked out again when the face under the sketch is moved by any earlier step while their source stays the same | [Projected edges](../narrative/architecture/projected-edges.md) |
| 0.10.9 | 2026-12-30 | implemented | #424 | C10: Sources looks for an edge in the body as it stood before the sketch, so a cut made from the sketch does not break the link; Changes also follows a change of a step before the source | [Projected edges](../narrative/architecture/projected-edges.md) |
| 0.10.9 | 2026-12-16 | implemented | #20 | The tool Project copies a clicked edge, or all edges of a clicked face, of any part into the sketch, linked to the source by the names of its two faces. The copy is fixed, follows every change of the source before the sketch is solved, takes rules and bounds regions. The same edge is never taken twice, and one built from this sketch is refused. Curves that are no line, circle, arc or whole ellipse become a spline through 17 points | [Projected edges](../narrative/architecture/projected-edges.md), [Sketches on planes and faces](../narrative/architecture/sketches.md), [Kernel adapter](../narrative/architecture/kernel.md) |
