---
id: R-WOOD-004
title: Grain direction and the space's saw
status: active
version: pending
rev: 1
page: REQ.WOOD
slot: reqs
order: 4
source: [F-WOOD-2.C2, F-WOOD-2.C3, F-WOOD-2.AC2, F-WOOD-2.AC5]
constrained_by: [A-UI-1, A-PROF-1, A-DOC-1, M-STOCK-1]
design: [SCR-WOOD-02.E2, SCR-WOOD-02.E3, SCR-WOOD-02.E5, SCR-WOOD-02.S3, SCR-WOOD-02.A1, UXR-WOOD-001]
requires: [R-WOOD-003]
hash: 7ed58c53f965
pins: [specification@0.20.9]
refs: [A-DOC-1, A-PROF-1, A-UI-1]
---

C1: A-UI-1 MUST draw an arrow along the grain on the rectangle while it is drawn, and on the selected part afterwards.
C2: A-UI-1 MUST name the two grain choices by the current side lengths, as "along the 20 in side", and by "length" and "width" when both sides are equal.
C3: A-DOC-1 MUST store the grain on the cut step as one of the part's own directions, length or width, so that it turns with the part; the default is the sheet's or board's grain where the part was drawn.
C4: A-PROF-1 MUST provide a saw profile with a kerf and a keep-grain setting, shipped as "Table saw" with 1/8 in and keep grain on, which a space can change with a file of the same ID in the folder `saws` of its shared folder; a file with a fault is left out and named.
C5: A-UI-1 MUST fill kerf and grain handling from the saw profile and explain each in one line on hover.
C6: A-UI-1 MUST say "MDF has no grain" for a stock without grain, and still store a direction when the member picks one.
V1: Names follow the size, the direction turns with the part, and the saw's values are filled in.
