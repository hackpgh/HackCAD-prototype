---
id: UC-DRAW-02
title: Change the model and bring the sheet along
status: active
version: 0.17.1
rev: 3
maturity: draft
area: DRAW
persona: all
serves: [F-DRW-1]
realizes: [F-DRW-1.UC-2]
satisfies: [F-DRW-1.AC4, F-DRW-1.AC5]
screens: [SCR-DRAW-01]
flow: FL-DRAW-02
source: [SRC-16#p18]
hash: ed759516e059
pins: [definition@0.12.4, design@0.17.4]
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
X3: S3 — only an edge like the measured one was found → the hint bar asks whether it is still the one, and Keep it keeps the dimension on that edge (SCR-DRAW-01.S7).
O1: The sheet matches the model, with no silent losses.
