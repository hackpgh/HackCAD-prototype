---
id: UC-ASM-03
title: Position whole parts with constraints
status: active
version: 0.16.7
rev: 1
maturity: draft
area: ASM
persona: [all]
serves: [F-ASM-4]
realizes: [F-ASM-4.UC-1, F-ASM-4.UC-2]
satisfies: [F-ASM-4.AC1, F-ASM-4.AC2, F-ASM-4.AC3, F-ASM-4.AC4, F-ASM-4.AC5]
screens: [SCR-ASM-01, SCR-ASM-04]
flow: FL-ASM-03
source: [SRC-28#p19, SRC-18#p37]
hash: cea5e30c6aaf
pins: [definition@0.11.1, design@0.16.6]
refs: [SCR-ASM-04]
---

G1: Line parts up with the case, and see what is still free.
P1: The parts are in an assembly or on a board.
T1: The member selects a part and clicks Position.
S1: The panel offers the constraints that fit the selection (SCR-ASM-04); the member picks Centre on.
S2: The member clicks the screen opening; the part moves to it and turns solid.
S3: For four buttons, the member picks Equal spacing and types one value.
S4: The status block reads "6 placed · 2 free"; the member drags a free part.
X1: S2 — the constraint contradicts another → the conflict card names both in words, and nothing moves.
X2: S4 — the part is only partly placed → it moves along its arrows only.
X3: S4 — the part is placed → it does not move, and the hint bar says what is holding it.
O1: The constraints are stored with the parts and listed with each one.
