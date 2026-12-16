---
requirement: R-SKT-006
title: A sketch follows its face and survives losing it
status: implemented
version: 0.8.11
date: 2026-12-16
issue: 28
---

# R-SKT-006 — A sketch follows its face and survives losing it

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.8.11 | 2026-12-16 | implemented | #28 | The face is found by its name, also on a divided face or after a line was drawn again. A face that is only likely is offered and never taken by itself; the sketch keeps its plane until then. Fix in the strip opens the repair card | [Sketches on planes and faces](../narrative/architecture/sketches.md), [Names of faces and edges](../narrative/architecture/naming.md) |
| 0.8.11 | 2026-12-15 | implemented | #14 | Every sketch is placed again after each command: it follows its face, stays at its last plane as face lost when the face is gone, returns with the same face and never takes another; banner and Pick a new face in one undo step. Names exist for the faces of extruded rectangles, the only bodies so far | [Sketches on planes and faces](../narrative/architecture/sketches.md), [3D view](../narrative/architecture/viewport.md) |
