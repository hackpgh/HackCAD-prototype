---
id: R-APP-028
title: Rename a part, a sketch or a step in place
status: active
version: 0.19.2
rev: 2
page: REQ.APP
slot: reqs
order: 28
source: [F-APP-6.C1, F-APP-6.C3, F-APP-6.C4, F-APP-6.AC1, F-APP-6.AC2, F-APP-6.AC4, F-APP-6.AC5, F-APP-6.AC6, SRC-41]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-APP-002, R-SKT-038]
design: [SCR-MODEL-01.E1, SCR-MODEL-01.E2, SCR-MODEL-01.S6, SCR-MODEL-01.I4, SCR-MODEL-01.I6, SCR-SKETCH-06.I2, SCR-SKETCH-06.I4, SCR-SKETCH-01.I1, UC-MODEL-13]
hash: c860cc46168d
refs: [A-DOC-1, A-UI-1, R-APP-029]
pins: [specification@0.20.18]
---

C1: A-UI-1 MUST put a name field over a row's name, with the whole name selected, on a double-click on the name of a part, step or sketch row in the model tree or on a row of the Sketches tab, on F2 with one such row selected, and on Rename in the row's right-click menu.
C2: A-UI-1 MUST NOT open a sketch, roll back the history or change the selection on that double-click, beyond selecting the row that was double-clicked.
C3: A-UI-1 MUST open or close a part with a single click on its arrow, and start no rename from a click on the arrow.
C4: A-UI-1 MUST keep the new name on Enter, and keep the old name on Esc, on a click elsewhere and when the focus leaves the field.
C5: A-DOC-1 MUST refuse a name that is empty or only spaces with "A name can't be empty", and refuse a name that another part of the project has, for a part, or that another sketch or step of the project has, for a sketch or step, with "Another part is called ‹name›", "Another sketch is called ‹name›" or "Another step is called ‹name›", comparing after taking spaces off both ends and ignoring letter case, and leave the project unchanged.
C6: A-UI-1 MUST show the reason of C5 under the field while the field stays open, and keep the field open on Enter until the name is accepted or Esc is pressed.
C7: A-DOC-1 MUST rename with the commands rename_part and rename_feature as one undo step, keep the name without the spaces at its ends, and send no command when the name in the field is the same as before.
C8: A-UI-1 MUST show a new name, after a rename and after its undo or redo, in the model tree, the Sketches tab, the history bar, the label of a sketch drawn in place, tooltips and the Name field of R-APP-029 without a reload of the project.
C9: A-UI-1 MUST open a sketch for editing on Enter on its row in the model tree or the Sketches tab, and on Edit sketch in the row's right-click menu.
C10: A-UI-1 MUST offer a right-click menu on the rows of the model tree and the Sketches tab with, for a sketch, Edit sketch, Rename and Delete; for a part, Rename and Delete; and for a step, Edit, Rename and Delete, each doing what the same entry in the history bar's menu does.
C11: A-UI-1 MUST give the name field the accessible name "New name of ‹name›" and make the reason of C6 heard when it appears.
V1: A double-click on a sketch's name opens the sketch, or a rename that one undo does not take back everywhere.
