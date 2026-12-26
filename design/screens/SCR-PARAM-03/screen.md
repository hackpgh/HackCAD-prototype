---
id: SCR-PARAM-03
title: Variant table
status: active
version: 0.17.0
rev: 2
area: PARAM
serves: [F-PRM-3]
satisfies: [F-PRM-3.AC1, F-PRM-3.AC2]
source: [SRC-15#p29, SRC-18#p31, SRC-18#p40, SRC-25#p13, SRC-25#p14]
maturity: draft
hash: a6dc05f3cafa
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-PARAM-04]
---

E1: Columns to vary | tick boxes over the project's parameters, in one line that scrolls sideways when they do not all fit | ticking adds a column filled with the present values
E2: Variant row | thumbnail, name, one value field per column, quantity | a click on the thumbnail or the name brings the model to those sizes
E3: + Add variant | fixed label | adds a row copied from the selected one
E4: Show all | toggle | shows every variant side by side in the viewport, named
E5: Status mark | green tick or red warning with a reason | per row, in a Status column after Quantity; the row the model has at present is highlighted
E6: Export ▸ Batch link | fixed label | opens DLG-PARAM-04
S1: state empty: no variants → "One model, many sizes · Tick what should vary, then add a row"
S2: state no parameters: → "Name some sizes first", with a link to the Values tab
S3: state drawing pictures: → a placeholder with a progress mark until the thumbnail is ready
S4: state failed row: → the row is red with the reason, such as "Divider 2 runs into a magnet hole"
I1: entry: Parameters ▸ Variants
I2: the model cuts to the chosen row's sizes; it does not animate
I3: Delete removes the selected row while no value is being typed; dragging a row by its number at the left reorders rows
A1: the table announces row and column; the status reads "Tools, 3 by 2 by 6, builds without errors"
