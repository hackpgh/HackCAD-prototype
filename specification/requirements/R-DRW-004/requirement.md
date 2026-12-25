---
id: R-DRW-004
title: Dimensions by clicking edges
status: active
version: pending
rev: 1
page: REQ.DRW
slot: reqs
order: 4
source: [F-DRW-1.C4, F-DRW-1.C6, F-DRW-1.AC4, F-DRW-1.AC5]
constrained_by: [A-DRW-1, A-NAME-1, A-UI-1, M-DRW-1]
design: [SCR-DRAW-01.I2, SCR-DRAW-01.I8, SCR-DRAW-01.S3, SCR-DRAW-01.S7, SCR-DRAW-01.A1, UXR-DRAW-001]
requires: [R-DRW-002]
hash: 0c7332a20004
pins: [specification@0.12.6]
refs: [A-DRW-1, A-UI-1]
---

C1: A-UI-1 MUST create, from the picked geometry, a length for one straight edge, a diameter for a full circle, a radius for an arc, a distance for two parallel edges or two points, and an angle for two edges that are not parallel.
C2: A-DRW-1 MUST measure the model and not the paper, so that a dimension's value does not depend on the view's scale.
C3: A-DRW-1 MUST attach each dimension to persistent names of the model's edges or vertices, and show the new value on the same geometry after a rebuild.
C4: A-DRW-1 MUST keep a dimension whose geometry is gone, drawn in amber with its last value, and leave it out of exports until it is repaired or removed.
C5: A-DRW-1 MUST draw every dimension in the Standard style, with text 3.5 mm high, whatever the member's viewport style is.
C6: A-DRW-1 MUST show values in the document's units: fractions to 1/32 in for woodworking, three decimals in inches or millimetres for machining, and up to two decimals in millimetres otherwise.
C7: A-DRW-1 MUST refuse a dimension in an isometric view and say "Dimension a flat view instead".
C8: A-DRW-1 MUST keep the last value of a dimension when only an edge like the one it measured is found, mark it and leave it out of exports as in C4, until the member accepts that edge, picks another or removes the dimension.
V1: Each kind of pick gives the right value, values follow the model, and lost ones are amber.
