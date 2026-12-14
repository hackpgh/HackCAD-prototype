**Requirement.** Parameters ▸ Variants opens a table. Tick the parameters that should vary, and each becomes a column filled with its present value. Each row is a variant: a name, its values, and a quantity, which the print layout uses. A new row starts as a copy of the selected one. Cells take numbers, formulas and names like any value field, and yes/no parameters are switches. Names must be different.

A variant's values stand in for the project's, which do not change. Printer and material values cannot vary here, since they belong to their profiles. Unticking a column removes its values, and one undo brings them back.

**Rationale.** PM-4 and MX-8. A variant is only a named set of values, so the model exists once and every later fix reaches all sizes.

**Verification.** The four bins of SRC-25 are entered, saved, reopened and evaluated.

- TC-1 (GoogleTest): The four bins.
- TC-2 (Qt Test): Columns and cells.
- TC-3 (GoogleTest): Names and quantities.
- TC-4 (Qt Test): Untick a column.
