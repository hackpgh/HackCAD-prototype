---
id: UC-DRAW-01
title: Draw a part and take it to the bench
status: active
version: 0.1.0
rev: 0
maturity: draft
area: DRAW
serves: [F-DRW-1, F-DRW-2]
realizes: [F-DRW-1.UC-1, F-DRW-2.UC-1, F-DRW-2.UC-2]
satisfies: [F-DRW-1.AC1, F-DRW-1.AC2, F-DRW-1.AC3, F-DRW-1.AC6, F-DRW-2.AC1, F-DRW-2.AC2, F-DRW-2.AC4]
screens: [DLG-DRAW-01, SCR-DRAW-01]
flow: FL-DRAW-01
source: [SRC-15#p9, SRC-16#p17, SRC-20#p16, SRC-20#p17]
hash: 4c20e4ed5e0f
pins: [definition@0.3.0, design@0.4.8]
---

G1: Get a true-scale, dimensioned sheet of a part (SRC-15#p9 UC-05).
P1: The project has a part with a solid body.
T1: The member clicks the Drawing tab.
S1: The member clicks New sheet; DLG-DRAW-01 has the sheet, projection and template filled in.
S2: The member clicks Create sheet; SCR-DRAW-01 shows the views, the scale and the title block.
S3: The member clicks Section and draws a line across the top view.
S4: The member clicks Import model dims.
S5: The member clicks one more edge to add a missing dimension.
S6: The member checks the title block and exports the sheet.
X1: S1 — the project has no solid → the dialog says so and points to Model
X2: S3 — the line misses the part → "The line does not cross the part", and the line stays active
X3: S4 — the model has no dimensions → "No model dimensions to import", nothing changes
X4: S4 — a dimension has no free place → it is listed in the panel as "Not placed", to be dragged onto the sheet
O1: The sheet is stored in the project and follows the model.
<!-- file: prose.md -->
The tutorial's router table sheet follows these steps exactly, with a section through the bit opening.
