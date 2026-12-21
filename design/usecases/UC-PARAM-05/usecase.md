---
id: UC-PARAM-05
title: Let a switch turn a feature on or off
status: active
version: 0.16.7
rev: 1
area: PARAM
serves: [F-PRM-4]
realizes: [F-PRM-4.UC-1]
satisfies: [F-PRM-4.AC1, F-PRM-4.AC2, F-PRM-4.AC3]
persona: all
screens: [SCR-PARAM-04, SCR-PARAM-01]
flow: FL-PARAM-05
source: [SRC-18#p31, SRC-18#p32, SRC-25#p12]
maturity: draft
hash: 91cb48f9eba4
pins: [definition@0.11.1, design@0.16.6]
refs: [SCR-PARAM-04]
---

G1: Make the magnet holes optional.
P1: The yes/no parameter magnets and the hole pattern exist.
T1: The member opens the pattern's panel, or right-clicks the feature ▸ Only when.
S1: In the Condition row choose magnets = yes (SCR-PARAM-04).
S2: In the Parameters panel switch magnets to no. The holes disappear, and the feature is greyed in the history.
S3: Hover the greyed step to read its condition.
X1: S1 — there is no yes/no parameter yet → the row offers New yes/no parameter.
O1: One switch adds and removes the holes.
