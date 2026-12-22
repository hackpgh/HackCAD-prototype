---
id: UC-DRAW-03
title: Finish a shop drawing with holes and tolerances
status: active
version: 0.16.7
rev: 2
maturity: draft
area: DRAW
persona: all
serves: [F-DRW-3, F-DRW-4, F-DRW-2]
realizes: [F-DRW-3.UC-1, F-DRW-4.UC-1]
satisfies: [F-DRW-2.AC3, F-DRW-3.AC1, F-DRW-3.AC2, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC3, F-DRW-4.AC4]
screens: [SCR-DRAW-01]
flow: FL-DRAW-03
source: [SRC-15#p9, SRC-16#p24, SRC-22#p19]
hash: 2fc05511a293
pins: [definition@0.11.2, design@0.16.15]
refs: [UC-15]
---

G1: Make a drawing a machinist can work from (SRC-15#p9 UC-15).
P1: A sheet of a machined part exists, with its holes made by the hole tool.
T1: The member opens the sheet.
S1: The member selects the top view and clicks Hole table.
S2: The member clicks Import model dims; fits and tolerances come along.
S3: The member checks the general tolerance in the title block.
S4: The member selects a face and clicks Tolerance ▸ Datum, then a bore and Tolerance ▸ Position.
S5: The member exports the sheet.
X1: S1 — the view has no holes → "No holes face this view"
X2: S4 — no datum exists yet → the panel asks for a datum face first
O1: The sheet has a hole table, callouts, finish symbols and tolerances that follow the model.
