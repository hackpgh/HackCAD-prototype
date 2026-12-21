---
requirement: R-SKT-056
title: A sketch has an origin that the member can set
status: implemented
version: 0.20.4
date: 2026-12-21
issue: 300
---

# R-SKT-056 — A sketch has an origin that the member can set

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.20.4 | 2026-12-21 | implemented | #300 | Every sketch has an origin: Sketch::origin, set and reset by the command set_origin, kept through rebuild, saving and undo; none stored means the plane's 0,0. SketchOrigin adds Set origin here, Set origin… (DLG-SKETCH-06) and Reset origin to the right-click menu; SketchOriginMark draws the mark, the letter O and the cross left at the plane's 0,0. Grid, axes and rulers count from it, and Dimension takes the mark as a point. Rules made to the origin keep it in Constraint::from. The origin is not linked to the point it was set on, and a formula is worked out once | [Sketches on planes and faces](../narrative/architecture/sketches.md), [Dimensions of a sketch](../narrative/architecture/dimensions.md), [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
