---
id: R-APP-029
title: A Name field in Properties
status: active
version: 0.19.2
rev: 1
page: REQ.APP
slot: reqs
order: 29
source: [F-APP-6.C2, F-APP-6.AC3, SRC-41]
constrained_by: [A-UI-1]
requires: [R-APP-028]
design: [SCR-MODEL-01.E6, SCR-SKETCH-02.E7, SCR-SKETCH-02.I3]
hash: a8fb6a2b9b84
refs: [A-UI-1, R-APP-028]
pins: [specification@0.21.3]
---

C1: A-UI-1 MUST show a field labelled "Name" at the top of the Properties panel with the name of the one part, sketch or step selected in the Model workspace, and none when several or none are selected.
C2: A-UI-1 MUST show the Name field of the open sketch at the top of the right panel while a sketch is open, above the Constraints list and any shape section.
C3: A-UI-1 MUST rename as R-APP-028 does, with its rules and reasons, when Enter is pressed in the Name field or the field is left with a changed name, and put the old name back on Esc or when the name is refused and the field is left.
C4: A-UI-1 MUST show in the Name field a name changed elsewhere, or by undo or redo, at once.
C5: A-UI-1 MUST give the field the accessible name "Name" and its reason the role of an alert.
V1: A name typed into Properties that does not show in the model tree, or a refused name that is kept.
