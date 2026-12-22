---
id: R-DRW-001
title: Sheets, projection and scale
status: active
version: 0.20.18
rev: 2
page: REQ.DRW
slot: reqs
order: 1
source: [F-DRW-1.C2, F-DRW-1.C3, F-DRW-1.AC1, F-DRW-1.AC2, F-DRW-1.AC7]
constrained_by: [A-DRW-1, A-UI-1, M-DRW-1]
design: [DLG-DRAW-01.E1, DLG-DRAW-01.E2, DLG-DRAW-01.E3, DLG-DRAW-01.E5, DLG-DRAW-01.S1, DLG-DRAW-01.S2, DLG-DRAW-01.E4, DLG-DRAW-01.E6, DLG-DRAW-01.I1, DLG-DRAW-01.I2, DLG-DRAW-01.A1, SCR-DRAW-01.I1]
hash: bc5f1e8ecf94
pins: [specification@0.12.6]
refs: [A-DRW-1, A-UI-1]
---

C1: A-DRW-1 MUST support the sheets Letter 11 × 8.5 in, Tabloid 17 × 11 in, A4 297 × 210 mm and A3 420 × 297 mm, landscape or portrait.
C2: A-DRW-1 MUST place the four standard views as front, top, right and isometric; in third angle the top view is above the front view and the right view to its right, and in first angle the top view is below and the right view to its left.
C3: A-DRW-1 MUST place top, bottom and isometric views instead when the template asks for flat parts and the part is a plate with features on its bottom face, its thickness being less than a quarter of its width.
C4: A-DRW-1 MUST choose the largest scale at which all views fit with 10 mm between them and to the border and title block, from 1:1, 1:2, 1:4, 1:8, 1:16, 1:32, 1:64 in inch documents and 2:1, 1:1, 1:2, 1:5, 1:10, 1:20, 1:50, 1:100 in millimetre documents.
C5: A-DRW-1 MUST write the scale in the title block, and beside any view whose scale differs.
C6: A-DRW-1 MUST report a part that does not fit at the smallest scale, and name the next larger sheet when there is one.
C7: A-UI-1 MUST preselect Letter and third angle in inch documents and A4 and first angle in millimetre documents, unless the type profile says otherwise.
C8: A-UI-1 MUST disable Create sheet and show the reason when the project has no solid body.
C9: A-UI-1 MUST offer the templates Plain, Shop drawing, Woodworking plan and Casting in the new-sheet dialog, store the choice with the sheet, and show the scale it picked in the preview before the sheet is made.
V1: View positions, chosen scales and sheet sizes match the expected ones for known parts in both projections.
