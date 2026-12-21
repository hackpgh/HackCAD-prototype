---
requirement: R-SKT-055
title: Rulers along the edges of the sketch view
status: implemented
version: 0.20.3
date: 2026-12-21
issue: 299
---

# R-SKT-055 — Rulers along the edges of the sketch view

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.3 | 2026-12-21 | implemented | #299 | Rulers along the bottom and left edges of the view while a sketch is open and the view looks straight at its plane: SketchRulers (sketch_rulers.h) labels every n-th grid line in the project's units from the plane's 0,0 with a tick and names the axes at the ends; Label::under of the renderer puts the texts over the grid and under the shapes. The local origin of R-SKT-056 is a parameter only. Inch steps go 1, 2, 5, so a fraction such as 1 1/4 can be a labelled step | [Sketches on planes and faces](../narrative/architecture/sketches.md), [3D view](../narrative/architecture/viewport.md) |
