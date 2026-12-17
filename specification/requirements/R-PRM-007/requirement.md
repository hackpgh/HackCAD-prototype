---
id: R-PRM-007
title: Make a parameter from sizes that exist already
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 7
source: [F-PRM-1.C3]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-006]
design: [SCR-SKETCH-04.E7, DLG-PARAM-01.E3, SCR-PARAM-02.I2]
hash: b9ff63748d5d
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST offer Make parameter on the right-click menu of a driving dimension and of any value field.
C2: A-PRM-1 MUST suggest a name from the value's label, in lower case with _ for spaces, such as corner_radius from "Corner radius", and add _2, _3 and so on when the name exists.
C3: A-DOC-1 MUST create the parameter with the value's present text and let it drive the value, as one undo step, without a change in size.
C4: A-UI-1 MUST offer Use one parameter when several dimensions or fields of the same kind and equal value are selected.
C5: A-DOC-1 MUST on Use one parameter drive all the selected values from one new or chosen parameter, as one undo step.
C6: A-UI-1 MUST show Use one parameter in grey with the differing values, such as "These sizes aren't equal: 8 and 10", when they differ by more than 1e-6 mm or 1e-6 rad.
V1: One dimension and then three equal ones are turned into parameters, and the model's volume does not change.
