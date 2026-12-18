---
id: UC-PARAM-02
title: Name a number while typing it
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1]
realizes: [F-PRM-1.UC-2]
satisfies: [F-PRM-1.AC3]
persona: all
screens: [SCR-PARAM-02, DLG-PARAM-01, SCR-SKETCH-04]
flow: FL-PARAM-01
source: [SRC-15#p39, SRC-18#p4, SRC-24#p4]
maturity: draft
hash: fe09f7234103
pins: [definition@0.5.1, design@0.10.8]
---

G1: Turn a number into a named value without leaving the drawing.
P1: A value field is open, or a dimension exists.
T1: The member types = in the field.
S1: A list shows the existing parameters with their values and narrows as the name is typed (SCR-PARAM-02).
S2: Type a name that does not exist, =r_side, and press Enter. A small row asks "r_side is new. Value?" (DLG-PARAM-01).
S3: Type 8 and press Enter. The parameter is created and the dimension reads r_side = R8 in purple.
S4: For an existing dimension, right-click it ▸ Make parameter; the name is suggested from its label.
S5: For several equal dimensions, select them ▸ right-click ▸ Use one parameter.
X1: S2 — the name is not allowed → the field says why and suggests one that is.
X2: S2 — Esc at the question → nothing is created, and the field returns to its text.
X3: S5 — the dimensions differ → Use one parameter is grey, with "These sizes aren't equal: 8 and 10".
O1: The parameter is in the Parameters panel and drives the dimension.
