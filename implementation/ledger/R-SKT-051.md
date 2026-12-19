---
requirement: R-SKT-051
title: Sketch on an origin plane without selecting one first
status: implemented
version: 0.13.0
date: 2026-12-18
issue: 244
---

# R-SKT-051 — Sketch on an origin plane without selecting one first

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.13.0 | 2026-12-18 | implemented | #244 | Sketch starts whatever is selected (body, step, edge, corner, several faces are dropped; one face is kept). While a new sketch waits, Top (XY), Front (XZ) and Right (YZ) buttons with tooltips sit in the hint bar after the sentence; pointing at one or focusing it (Tab) lights its plane, a click or Enter starts the sketch on it; they hide for Pick another face and once a sketch is open. The origin planes are squares about the origin whose half side is the bodies' largest distance from it plus 10 % of their largest extent, at least 50 mm; drawn, lit and clicked at that size. All clauses met. | [Sketches on planes and faces](../narrative/architecture/sketches.md), [3D view](../narrative/architecture/viewport.md) |
