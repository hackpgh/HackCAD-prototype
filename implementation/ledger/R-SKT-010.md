---
requirement: R-SKT-010
title: Obvious rules are added while drawing
status: implemented
version: 0.8.12
date: 2026-12-30
issue: 424
---

# R-SKT-010 — Obvious rules are added while drawing

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.12 | 2026-12-30 | implemented | #424 | C13: on a face of a body a new point also joins its corners, the middles of its edges and the centres of its round ones, or lies on an edge, exactly; the edge comes in as projected construction geometry, so the point follows the body. Not caught: round faces, splines, a finished point that is dragged | [Projected edges](../narrative/architecture/projected-edges.md), [Drawing in a sketch](../narrative/architecture/sketch-drawing.md) |
| 0.8.12 | 2026-12-15 | implemented | #15 | Level, upright, joined, midpoint, on curve, tangent, parallel and square rules, and a lock at the origin, shown before they are added and never against the others; a reach of 8 pixels times the interface scale; Alt adds none | [Drawing in a sketch](../narrative/architecture/sketch-drawing.md) |
