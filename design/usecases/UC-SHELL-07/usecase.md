---
id: UC-SHELL-07
title: Preview a finish
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-6]
realizes: [F-VIEW-6.UC-1, F-VIEW-6.UC-2]
satisfies: [F-VIEW-6.AC1, F-VIEW-6.AC2, F-VIEW-6.AC3]
persona: [all]
screens: [SCR-SHELL-09, SCR-SHELL-06]
flow: FL-SHELL-07
source: [SRC-26#p16, SRC-24#p19]
hash: 446ed497ecec
pins: [definition@0.11.2, design@0.16.15]
---

G1: Judge materials before buying or printing.
P1: The model has the bodies to compare.
T1: The member wants to see how the piece will look.
S1: The member selects the top and aprons and clicks "Appearance".
S2: In SCR-SHELL-09 the member clicks "Walnut", then selects the legs and clicks "Maple".
S3: The member clicks a board and drags its grain arrow to run lengthwise.
S4: The member turns on View ▸ "Realistic".
S5: For a print, the member chooses "Show print colours" in SCR-SHELL-06, then "Show materials" to return.
X1: S1 — nothing is selected → the panel asks for a body
O1: The looks are stored with the bodies; sizes and exports are unchanged.
