---
id: R-DRW-003
title: Title block and sheets that follow the model
status: active
version: 0.20.18
rev: 1
page: REQ.DRW
slot: reqs
order: 3
source: [F-DRW-1.C5, F-DRW-1.AC4, F-DRW-1.AC6]
constrained_by: [A-DRW-1, A-DOC-1, M-DRW-1]
design: [SCR-DRAW-01.E2, SCR-DRAW-01.E3, SCR-DRAW-01.S1, SCR-DRAW-01.S2, SCR-DRAW-01.S4]
requires: [R-DRW-002]
hash: add9382e8714
pins: [specification@0.20.9]
refs: [A-DOC-1, A-DRW-1]
---

C1: A-DRW-1 MUST fill the title block with the part name, material, scale, units, general tolerance, the member's name, the date the sheet was last changed, and "Sheet n of m".
C2: A-DRW-1 MUST take the material from the part's stock or material, and leave the cell empty, not guessed, when there is none.
C3: A-DOC-1 MUST store a title-block cell typed by the member as an override that later updates do not change, and restore the automatic value when the cell is cleared.
C4: A-DOC-1 MUST store sheets with their views, scales, positions and annotations in the document, and not their computed lines.
C5: A-DRW-1 MUST update every view of a changed part after the rebuild commits, without blocking the window, and finish within 1 s for a part with 50 features.
C6: A-DRW-1 MUST keep the last good lines of a view when the part fails to rebuild or was deleted, and mark the view with the reason.
V1: The title block and the views match the model after each kind of change, and overrides hold.
