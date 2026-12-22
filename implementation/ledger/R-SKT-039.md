---
requirement: R-SKT-039
title: Use a sketch again as an independent copy
status: implemented
version: 0.20.12
date: 2026-12-21
issue: 61
---

# R-SKT-039 — Use a sketch again as an independent copy

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.12 | 2026-12-21 | implemented | #61 | Use here ▸ Copy starts SketchCopyMode: a click on a face (askAboutFace), a ghost that follows the pointer by its anchor (list Anchor or A: circle and curve centres, the outline's centre, points, origin) and snaps to the face's edges, ends, centre and origin, R and M, a click, OK or Enter sends copy_sketch as one step and Esc nothing; the core moves shapes, rules and dimensions with sketch::moved(), keeps formulas, locks projected lines, stores the five-field placement that place_copy changes, and notes copiedFrom; TC-1 and TC-5 in sketch_shelf_test, TC-1 to TC-4 in sketch_copy tests. place_copy has no control in the window yet | [The Sketches panel and copies of a sketch](../narrative/architecture/sketch-copies.md) |
