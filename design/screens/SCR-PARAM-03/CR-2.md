---
id: SCR-PARAM-03.CR-2
target: SCR-PARAM-03
kind: correction
version: pending
date: 2026-12-23
issue: "#54"
summary: "as built (#54): the status is a column after Quantity and the present row is highlighted; the tick boxes are one line that scrolls sideways; the model cuts to a row's sizes; Delete works while no value is typed and rows are dragged by their number"
pins: [definition@0.11.2]
from: 9287ebb457ac
to: a6dc05f3cafa
---

## Clauses

@ E1 edit
~ Columns to vary | tick boxes over the project's parameters{+, in one line that scrolls sideways when they do not all fit+} | ticking adds a column filled with the present values
@ E5 edit
~ Status mark | green tick or red warning with a reason | per {+row, in a Status column after Quantity; the +}row{+ the model has at present is highlighted+}
@ I2 edit
~ the model [-animates-]{+cuts+} to the chosen [-row;-]{+row's+} [-with reduce motion-]{+sizes;+} it [-cuts-]{+does not animate+}
@ I3 replace
- Delete removes the selected row; drag reorders rows
+ Delete removes the selected row while no value is being typed; dragging a row by its number at the left reorders rows

## Files

(none)
