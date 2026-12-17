---
id: R-PRM-008
title: A named value shows its name, its number and its uses
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 8
source: [F-PRM-1.C4, F-PRM-1.AC6]
constrained_by: [A-PRM-1, A-UI-1]
requires: [R-PRM-006]
design: [SCR-PARAM-02.E4, SCR-PARAM-01.E10, UXR-PARAM-001.C2]
hash: 0a95266be455
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show a value driven by one parameter in purple as name = value, and a value from a longer formula in purple as the formula with its value, whenever the field is not being edited.
C2: A-UI-1 MUST list the other uses of the parameter when a purple value is hovered for 500 ms, each with the feature's name and the field's, such as "Extrude 2 distance".
C3: A-UI-1 MUST go to a use when it is clicked, by selecting its feature and showing its field.
C4: A-PRM-1 MUST return every use of a parameter: dimensions, feature fields, conditions, variant columns and other parameters' formulas.
C5: A-UI-1 MUST offer on a purple value to edit the parameter's value, which changes every use, or the formula of this field only.
C6: A-UI-1 MUST give purple values a contrast of at least 4.5:1 in every theme, and announce them as "from parameter ‹name›".
V1: A parameter with five kinds of uses is queried, and its purple values are read in a sketch, a panel and a table.
