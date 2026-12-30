---
id: R-DRW-012
title: Add a view to a sheet
status: active
version: 0.21.0
rev: 0
page: REQ.DRW
slot: reqs
order: 12
hash: 9270731cee62
source: [SRC-45, F-DRW-1.C7, F-DRW-1.AC8]
constrained_by: [A-DRW-1, A-UI-1, A-DOC-1]
design: [SCR-DRAW-01.E4, SCR-DRAW-01.I12]
requires: [R-DRW-002, R-DRW-003]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST offer under "Add view" front, back, left, right, top, bottom and isometric, also those already on the sheet.
C2: A-DRW-1 MUST add the view with the sheet's scale, and with the scale and settings of R-DRW-001 C5 and R-DRW-002 changeable afterwards.
C3: A-DRW-1 MUST line the view up with a projected view it stands beside, by the sheet's projection, unless the member places it freely.
C4: A-DOC-1 MUST make adding a view one undoable step and store the view with the sheet.
C5: A-UI-1 MUST refuse a place where the view's middle is off the paper, and say so.
V1: Each side of a known part is added in both projections and gives the lines expected for it.
