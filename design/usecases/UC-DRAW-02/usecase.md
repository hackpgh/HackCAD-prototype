---
id: UC-DRAW-02
title: Change the model and bring the sheet along
status: active
version: 0.16.7
rev: 2
maturity: draft
area: DRAW
persona: all
serves: [F-DRW-1]
realizes: [F-DRW-1.UC-2]
satisfies: [F-DRW-1.AC4, F-DRW-1.AC5]
screens: [SCR-DRAW-01]
flow: FL-DRAW-02
source: [SRC-16#p18]
hash: 69e2afd7c2bc
pins: [definition@0.11.2, design@0.16.15]
refs: [SCR-DRAW-01]
---

G1: Keep a sheet true after a change.
P1: A dimensioned sheet exists.
T1: The member changes the model and returns to the Drawing tab.
S1: On SCR-DRAW-01 the views and values have changed already.
S2: The member looks at anything amber.
S3: The member clicks an amber dimension and picks another edge, or removes it.
X1: S2 — nothing is amber → there is nothing to do
X2: S1 — the model fails to rebuild → the sheet keeps its last good views and says so
O1: The sheet matches the model, with no silent losses.
