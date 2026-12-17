---
id: R-SKT-037
title: Pick a part's named features to project
status: active
version: 0.10.37
rev: 1
page: REQ.SKT
slot: reqs
order: 37
source: [F-SKT-6.C3, F-SKT-6.AC3]
constrained_by: [A-DOC-1, A-LIB-1, A-UI-1]
requires: [R-SKT-026]
design: [DLG-SKETCH-04]
hash: c087adea823d
pins: [specification@0.10.28]
refs: [A-DOC-1, A-LIB-1, A-UI-1]
---

C1: A-LIB-1 MUST list the named features of an inserted library part, as its template defines them.
C2: A-DOC-1 MUST list, for a part made in the project, its hole, slot and pattern features and the features the member has named.
C3: A-UI-1 MUST show the list under Project ▸ From part, with a tick for each feature that is already in the sketch.
C4: A-UI-1 MUST highlight a feature on the part while its row is hovered, also when other geometry hides it.
C5: A-DOC-1 MUST project all edges of a ticked feature that can be seen square to the sketch plane, as one undo step, and remove them when it is unticked.
C6: A-UI-1 MUST show "This part has no named features · Click its edges or faces instead" for an empty list.
C7: A-UI-1 MUST show a search field when the list has more than 10 rows.
C8: A-DOC-1 MUST NOT list a feature that is switched off, stands after the rollback bar, or is built from the sketch being drawn.
V1: A rail, a beam and a nut are picked by name, and the projected positions are compared with the parts.
