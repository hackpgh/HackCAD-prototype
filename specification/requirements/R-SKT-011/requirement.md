---
id: R-SKT-011
title: Closed outlines become regions
status: active
version: 0.8.12
rev: 1
page: REQ.SKT
slot: reqs
order: 11
source: [F-SKT-2.C4, F-SKT-2.AC3, F-SKT-2.AC6]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E10, SCR-SKETCH-01.S5]
hash: 07f1e10bac5f
pins: [specification@0.10.28]
refs: [A-SOLV-1, A-UI-1]
---

C1: A-SOLV-1 MUST find every smallest closed region bounded by the sketch's non-construction curves, whose ends meet within 1e-6 mm.
C2: A-SOLV-1 MUST treat a closed outline inside a region as a hole of that region and as a region of its own.
C3: A-SOLV-1 MUST name each region from the IDs of the entities that bound it, so that the name is the same after a rebuild that keeps those entities.
C4: A-UI-1 MUST shade each region lightly, and update the shading in the same frame in which the outline closes or opens.
C5: A-SOLV-1 MUST report no region for an outline that crosses itself, together with the crossing point and the two entities.
C6: A-UI-1 MUST circle the crossing and show "This outline crosses itself here" in the hint bar, where it waits while a shape is being drawn.
C7: A-SOLV-1 MUST give two areas that curves divide, such as two circles that cut each other, as separate regions, and no crossing.
V1: The region count, areas and names of each fixture sketch match the expected values.
