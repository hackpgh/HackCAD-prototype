---
id: SCR-PARAM-03
title: Variant table
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-3]
satisfies: [F-PRM-3.AC1, F-PRM-3.AC2]
source: [SRC-15#p29, SRC-18#p31, SRC-18#p40, SRC-25#p13, SRC-25#p14]
maturity: draft
hash: 1f7d87da0d1f
pins: [definition@0.2.0]
---

E1: Columns to vary | tick boxes over the project's parameters | ticking adds a column filled with the present values
E2: Variant row | thumbnail, name, one value field per column, quantity | a click on the thumbnail or the name brings the model to those sizes
E3: + Add variant | fixed label | adds a row copied from the selected one
E4: Show all | toggle | shows every variant side by side in the viewport, named
E5: Status mark | green tick or red warning with a reason | per row
E6: Export ▸ Batch link | fixed label | opens DLG-PARAM-04
S1: state empty: no variants → "One model, many sizes · Tick what should vary, then add a row"
S2: state no parameters: → "Name some sizes first", with a link to the Values tab
S3: state drawing pictures: → a placeholder with a progress mark until the thumbnail is ready
S4: state failed row: → the row is red with the reason, such as "Divider 2 runs into a magnet hole"
I1: entry: Parameters ▸ Variants
I2: the model animates to the chosen row; with reduce motion it cuts
I3: Delete removes the selected row; drag reorders rows
A1: the table announces row and column; the status reads "Tools, 3 by 2 by 6, builds without errors"
<!-- file: prose.md -->
The table that turns one model into a family of sizes.
