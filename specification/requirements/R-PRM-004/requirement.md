---
id: R-PRM-004
title: Rename and delete without breaking uses
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 4
source: [F-PRM-1.C6, F-PRM-1.AC7]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-003]
design: [DLG-PARAM-02]
hash: 2fabb3a87924
pins: [specification@0.10.15]
---

C1: A-PRM-1 MUST rename a parameter in every formula that uses it, as one undo step.
C2: A-DOC-1 MUST delete an unused parameter at once.
C3: A-UI-1 MUST ask for a used parameter what should replace it: its present value as a plain number, which is preselected, or another parameter of the same kind.
C4: A-PRM-1 MUST put the replacement in every formula that used the parameter, so that with the plain number no size changes.
C5: A-PRM-1 MUST refuse a replacement that would make a loop, and name the loop.
C6: A-DOC-1 MUST delete and replace as one undo step.
C7: A-UI-1 MUST list the places where the parameter is used in the question, and highlight a place that is clicked.
V1: A parameter with three uses is renamed, replaced by its value and replaced by another parameter; the formulas and sizes are compared.
