---
id: R-SKT-020
title: Arrows show how free geometry can move
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 20
source: [F-SKT-4.C1, F-SKT-4.AC1]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-002, R-SKT-016]
design: [SCR-SKETCH-01.E7]
hash: 611a1961b7a5
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST show on a selected free entity a double-headed arrow for each direction the solver reports, and a curved arrow for a rotation.
C2: A-UI-1 MUST show for a selected closed shape the arrows of the shape as a whole when it can move as a whole, and otherwise those of the edges that can move.
C3: A-UI-1 MUST show no arrow on fully defined geometry.
C4: A-UI-1 MUST update the arrows after every solve while the selection stays.
C5: A-REND-1 MUST draw the arrows at a constant size on screen, beside the geometry, and leave clicks to the geometry beneath.
V1: The arrow items of the two rectangles in SRC-18 are read and compared.
