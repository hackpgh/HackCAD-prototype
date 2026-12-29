---
id: UC-DRAW-03
title: Finish a shop drawing with holes and tolerances
status: active
version: pending
rev: 3
maturity: draft
area: DRAW
persona: all
serves: [F-DRW-3, F-DRW-4, F-DRW-2]
realizes: [F-DRW-3.UC-1, F-DRW-4.UC-1]
satisfies: [F-DRW-2.AC3, F-DRW-3.AC1, F-DRW-3.AC2, F-DRW-3.AC3, F-DRW-4.AC1, F-DRW-4.AC2, F-DRW-4.AC3, F-DRW-4.AC4]
screens: [SCR-DRAW-01]
flow: FL-DRAW-03
source: [SRC-15#p9, SRC-16#p24, SRC-22#p19]
hash: 356281978f14
pins: [definition@0.12.3]
refs: [UC-15]
---

G1: Make a drawing a machinist can work from (SRC-15#p9 UC-15).
P1: A sheet of a machined part exists, with its holes made by the hole tool.
T1: The member opens the sheet.
S1: The member selects the top view and clicks Hole table.
S2: The member clicks Import model dims; fits and tolerances come along.
S3: The member checks the general tolerance in the title block.
S4: The member clicks Tolerance, a face and "Use as datum", then the bore and "Position", types the value and clicks OK.
S5: The member exports the sheet.
X1: S1 — the view has no holes → "No holes face this view"
X2: S4 — no datum exists yet → the panel asks to click the faces to measure from, and each one gets a letter
O1: The sheet has a hole table, callouts, finish symbols and tolerances that follow the model.
