---
title: Parameters and formulas
---

# Parameters and formulas

How a value gets a name and a formula, how changes spread, and the field and the question that show them. It realizes the
document scope of A-PRM-1 and implements R-PRM-001, R-PRM-002, R-PRM-004 and, in part, R-PRM-003, with the screens SCR-PARAM-02
and DLG-PARAM-02.

No panel of the app uses the field or the dialog yet. The parameters table (SCR-PARAM-01) is the first that will.

## Files

| File | What it does |
|---|---|
| `src/core/params/expression.h` | Reads a formula and works it out: numbers with or without a unit, names, `+ - * /`, a leading minus, parentheses. Says what is wrong and at which character. Written for this project, so there is no library. |
| `src/core/params/parameters.h` | All parameters of a model: their order, loops, uses, and `settle()`, which works out what a change reaches |
| `src/core/params/commands.h` | `add_parameter`, `edit_parameter`, `rename_parameter`, `delete_parameter`, and formulas in the settings of features |
| `src/core/params/views.h` | The views `parameters` and `expression` of `hc_query`, with values in the project's units |
| `src/shell/parameters.h` | Reads both views for the windows |
| `src/shell/value_field.h` | `ValueField`, SCR-PARAM-02 |
| `src/shell/delete_parameter_dialog.h` | `DeleteParameterDialog`, DLG-PARAM-02, and `deleteParameter()`, which asks only when it has to |

## From a typed text to a body

```mermaid
flowchart TD
  field["ValueField"] -->|"each key: view expression"| read["read_expression()"]
  read -->|"value, or reason and place"| field
  field -->|formulaChanged| host["The panel around it"]
  host -->|"edit_parameter, edit_extrude"| command["params::commands()"]
  command -->|"wrong name, kind, loop"| refused["refused, nothing changed"]
  command --> settle["settle(): what depends on it, in order"]
  settle --> model["New Model<br/><small>shares all that stayed</small>"]
  model --> body["Bodies of the features that changed"]
```

- **What is kept.** A parameter has an ID, name, formula, kind, scope (`document`), group, its place in the list, and `typed`, the
  unit that its plain numbers count in. A feature keeps `formulas` beside its `params`. The value of a parameter is not in the file;
  it is worked out when the file is opened.
- **Kinds.** Length in mm, angle in degrees, plain number, yes or no. A plain number beside a length, or alone in a length field, is a
  length in the unit it was typed in. A plain-number parameter that is the whole formula of a length becomes a length.
- **Changing the units** touches no formula. A field shows `2 mm` for a `2` that was typed in a millimetre project.
- **Order.** `settle()` takes the parameters that changed and everything that uses them, each after those it uses, and replaces only
  those. 500 parameters take about 0.4 ms (95th percentile, optimised, Apple silicon). `params_order.five_hundred_are_quick` (R-PRM-003 TC-5) judges the best 95th percentile of up to 5 batches of 100 changes against 5 ms, prints each batch, and checks that an evaluation slowed by 6 ms fails in 3 of 3 batches. In the simulator the times are [not judged](smoke-builds.md).
- **Depth.** A formula can be of any length, but has at most 100 brackets inside each other and 100 signs in a row (`DEEPEST`); the
  next one is a mistake with its place. Only brackets take stack: signs, sums and products are loops. `settle()` walks a chain of
  parameters with a list of its own, so that a chain can be of any length. JSON text has its own limit, 64 levels.
- **A long loop** is named in short, the first ten and the last of more than 20 names, because each of its members keeps the text.
- **A value that no body can have** stays. The feature keeps its formula and its shape is an error with the reason, until the value
  fits again.
- **Deleting with a replacement** puts the value with its unit (`2 mm`), or another name, into every formula, in one undo step.

## The value field

`ValueField` shows a number, or a formula in purple as `name = value`. While somebody types it offers the names that begin so
(`=` offers all) and writes the result below. A text without a value stays in the field, which gets a red border, the place marked
and the reason; the former formula stays in use. `formulaChanged` comes only for a formula that has a value of the right kind.

The host sends the command, and calls `refuse()` with the reason when the project does not take it.
`setOwner()` with the ID of a parameter makes the field follow that parameter. With the ID of a feature it only keeps that
feature out of the list of other uses; the host then calls `setFormula()` itself.

## Debugging

- `hc_query` with `parameters` gives every formula, value and use. With
  `{"formula":"wall * 2","kind":"length"}` the view `expression` gives what a field would show.
- `params_deep` runs on a thread with a stack of 512 KB (`tests/core/small_stack.h`), where recursion without a limit ends the
  program on every system. Use it for any new code that follows a formula or a chain.
- Tests: `params_*` in `core_tests`, `value_field_test`, `delete_parameter_test`, and both screens in `screens_test`.

## Known limits

- **Only `document` parameters.** Printer, material and template values, and variants, have no values yet.
- **Only the extrude takes formulas.** The test cases that name a shell (R-PRM-002 TC-3, R-PRM-003 TC-4, R-PRM-004 TC-1 and TC-2) run
  with extrudes until there are shells.
- **One refusal more.** Deleting with "its value now" is refused, with the reason, when a plain number is used as a number in one place
  and as a length in other units in another: no single text would keep every size.
- **No history with a cache.** Features without a changed value are kept as they are, but there is no evaluator that rebuilds from the
  first changed feature on (R-PRM-003 C5). TC-3 therefore checks which features are replaced, not a cache.
- **ValueField** has no right-click menu (SCR-PARAM-02.I2), no measured values in brackets (S6), and does not open the question for a
  new name (S2, DLG-PARAM-01): an unknown name is an error for now. The model does not preview a result while typing (S1).
- **Places in the question.** A click highlights a feature. A use in another parameter has nothing to highlight until
  there is a table (R-PRM-004 C7).
- **Two ways to write inches.** The field gives the other system in decimals, `0.75 in`; `LengthField` and the status bar still give
  fractions.
