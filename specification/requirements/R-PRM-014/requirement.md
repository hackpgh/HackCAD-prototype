---
id: R-PRM-014
title: A table of variants
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 14
source: [F-PRM-3.C1, F-PRM-3.AC1]
constrained_by: [A-DOC-1, A-PRM-1, A-UI-1]
requires: [R-PRM-006]
design: [SCR-PARAM-03.E1, SCR-PARAM-03.E2, SCR-PARAM-03.E3, SCR-PARAM-03.S1, SCR-PARAM-03.S2, SCR-PARAM-03.I3]
hash: ed972251d634
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST store for each variant a name that is unique in the project, a quantity of 0 or more, and one value for each varied parameter.
C2: A-UI-1 MUST let project and part parameters be ticked as columns, and leave out printer and material values.
C3: A-DOC-1 MUST fill a new column with the parameter's present value in every row, and a new row with the values of the selected row.
C4: A-UI-1 MUST use the value field of R-PRM-006 in each cell, and a Yes / No switch for a yes/no parameter.
C5: A-PRM-1 MUST evaluate a variant with its own values in place of the varied parameters, and leave the project's parameters as they are.
C6: A-DOC-1 MUST delete the column's values when a column is unticked, as one undo step.
C7: A-PRM-1 MUST refuse a cell whose value is of another kind than its parameter, or that makes a loop.
C8: A-UI-1 MUST show "One model, many sizes · Tick what should vary, then add a row" for an empty table, and "Name some sizes first" when there is no parameter.
V1: The four bins of SRC-25 are entered, saved, reopened and evaluated.
