---
id: UC-PARAM-05
title: Let a switch turn a feature on or off
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-4]
realizes: [F-PRM-4.UC-1]
satisfies: [F-PRM-4.AC1, F-PRM-4.AC2, F-PRM-4.AC3]
persona: all
screens: [SCR-PARAM-04, SCR-PARAM-01]
source: [SRC-18#p31, SRC-18#p32, SRC-25#p12]
maturity: draft
hash: 10dad047ebb5
pins: [definition@0.10.2, design@0.15.10]
---

G1: Make the magnet holes optional.
P1: The yes/no parameter magnets and the hole pattern exist.
T1: The member opens the pattern's panel, or right-clicks the feature ▸ Only when.
S1: In the Condition row choose magnets = yes (SCR-PARAM-04).
S2: In the Parameters panel switch magnets to no. The holes disappear, and the feature is greyed in the history.
S3: Hover the greyed step to read its condition.
X1: S1 — there is no yes/no parameter yet → the row offers New yes/no parameter.
O1: One switch adds and removes the holes.
<!-- file: prose.md -->
The feature stays in the history while it is off, so that nobody looks for a hole that used to be there.
