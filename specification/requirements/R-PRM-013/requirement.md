---
id: R-PRM-013
title: The Condition row and the greyed step
status: active
version: 0.19.14
rev: 1
page: REQ.PRM
slot: reqs
order: 13
source: [F-PRM-4.C2, F-PRM-4.C3, F-PRM-4.AC2]
constrained_by: [A-UI-1]
requires: [R-PRM-012]
design: [SCR-PARAM-04]
hash: e3aad87b9119
pins: [specification@0.12.6]
refs: [A-UI-1]
---

C1: A-UI-1 MUST show a Condition row as the last row of every feature's panel, which offers Always, each yes/no parameter with = yes and = no, and New yes/no parameter.
C2: A-UI-1 MUST open the panel at this row from Only when on a step's right-click menu in the history, and disable Only when, with the reason as its tooltip, on a sketch and on a step that has no panel.
C3: A-UI-1 MUST preview the model when another condition is picked, before the panel is accepted.
C4: A-UI-1 MUST show a feature whose condition is not met in grey in the history and in the model tree, and keep it in its place.
C5: A-UI-1 MUST show "Off: only when magnets = yes", with the feature's own condition, when the greyed step is hovered.
C6: A-UI-1 MUST let the settings of a feature that is off be edited, with "Off at the moment" beside the row.
C7: A-UI-1 MUST distinguish a step that is off by its condition from one that is suppressed by hand, in the hover text.
V1: Every registered feature type's panel is opened and checked for the row.
