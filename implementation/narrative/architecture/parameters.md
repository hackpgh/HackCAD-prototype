---
title: Parameters and formulas
---

# Parameters and formulas

How a value gets a name and a formula, what a name means where, how changes spread, how values go from project to project, and the
windows for it. It realizes the project and part scopes of A-PRM-1 and implements R-PRM-001, R-PRM-002, R-PRM-004, R-PRM-011 and, in
part, R-PRM-003, R-PRM-009 and R-PRM-010, with the screens SCR-PARAM-01 (in part), SCR-PARAM-02, DLG-PARAM-02 and DLG-PARAM-03.

No panel of the app uses the value field yet: values cannot be typed in the Parameters panel so far.

## Files

| File | What it does |
|---|---|
| `src/core/params/expression.h` | Reads a formula and works it out: numbers with or without a unit, names, `+ - * /`, a leading minus, parentheses. Says what is wrong and at which character. Written for this project, so there is no library. |
| `src/core/params/parameters.h` | All parameters of a model: their order, loops, uses, and `settle()`, which works out what a change reaches |
| `src/core/params/names.h` | Scopes: what a name in a formula means, and the values from outside |
| `src/core/params/commands.h` | The commands for parameters, the printer and the stock, and formulas in the settings of features |
| `src/core/params/edits.h` | What these commands share: names that are allowed, rewriting formulas, and finding places that a change would misread |
| `src/core/params/sets.h` | Sets as text: writing, looking at and adding them |
| `src/core/params/views.h` | The views `parameters` and `expression` of `hc_query`, with values in the project's units |
| `src/shell/parameters.h` | Reads both views for the windows |
| `src/shell/value_field.h` | `ValueField`, SCR-PARAM-02 |
| `src/shell/delete_parameter_dialog.h` | `DeleteParameterDialog`, DLG-PARAM-02, and `deleteParameter()`, which asks only when it has to |
| `src/shell/parameters_panel.h` | `ParametersPanel`, SCR-PARAM-01 |
| `src/shell/paste_parameters_dialog.h` | `PasteParametersDialog`, DLG-PARAM-03, and `pasteParameters()` |
| `src/shell/lock.h` | The padlock beside values that cannot be changed here |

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

- **What is kept.** A parameter has an ID, name, formula, kind, scope (`document` for the project, or the ID of a part), group, its place in the list, and `typed`, the
  unit that its plain numbers count in. `exposed` marks a setting that other parts may read. `last` is the last value of a formula that
  has none now. Files from before there were part scopes hold only `document` and open unchanged. A feature keeps `formulas` beside its `params`. The value of a parameter is not in the file;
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

## What a name means

A formula is kept as text with names, not with IDs. `Names` in `names.h` says what a name stands for, in this order:

1. a parameter of the part that the formula is in;
2. a parameter of the project.

| Written | Means |
|---|---|
| `printer.slip` | a value of the project's printer |
| `stock.thickness` | a value of the stock of the part that the formula is in |
| `rail.length` | the setting `length` that the part `rail` exposes |

- **A setting that a part exposes** has a formula that reads the project's names, not those of its part.
- **A name that hides another.** Adding, renaming or moving a parameter can change what a name means in other formulas. `follow_names()`
  rewrites those that mean the changed parameter. `misread()` then compares what every formula meant before and after; a place that would
  mean something else, or lose its value, refuses the command and is named. A new part value may hide a project value on purpose.
- **Loops** are found across scopes, because `settle()` follows IDs and not names.
- **Moving** a value keeps its ID and formula and ends `exposed`.
- **Parts.** Renaming a part rewrites `rail.length` in all formulas. Deleting one deletes its parameters, and is refused while another
  place uses one of its settings.

## Values from outside

`set_printer` and `set_stock` copy an ID, a name and length values into the document, so a project opens alike on a computer without
that profile. The commands for parameters refuse to change such a value and say where it is set. A formula that uses a value that is not
given any more shows the reason and keeps the last value beside it.

!!! note "Who sends the values"
    HackCAD brings no printer, material or library values. Until the printer profiles (#48) and the material library (#73, #84) exist,
    only tests send `set_printer` and `set_stock`. Nothing is made up in their place: a formula with `printer.slip` is an error that says so.

## Sets

A set is text on the clipboard. `parameter_set` writes the chosen parameters and, as plain values, those that they use but that were not
chosen. Units are written out, so a set from a project in inches keeps its sizes. `parameter_paste` takes the same arguments as the
command `paste_parameters` and tells what it would do: each name is `new`, `same` or a `clash`.
A name that a copied formula uses and the project has means the project's parameter, and the view names each of them under `used`.

Nothing is overwritten without a choice: for a clash the command keeps the project's value unless `choices` says `theirs` or `new` with
another name. All goes into the project scope, in one group and one undo step.

## The panel

`ParametersPanel` lies over the 3D view at its left edge and keeps off the buttons at the right. The button Parameters in the tool bar
opens and closes it; another tool or a sketch closes it. It can copy, paste, move and delete. **+ Add** and **Rename** are disabled and
say why. It is a child of the view, and the view deletes it.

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
- Tests: `params_*` in `core_tests` (`params_scopes`, `params_sources` and `params_sets` for what is above), `value_field_test`,
  `delete_parameter_test`, `parameters_panel_test`, `paste_parameters_test`, `closing_test` for the order of deletion, and the screens in
  `screens_test`.

## Known limits

- **No template values and no variants.** They wait for parts made from templates (R-PRM-009 C1) and for the Variants tab.
- **No printer or stock can be chosen in the app**, and the link from a locked value to where it is set is disabled (R-PRM-010 C7). See
  [Values from outside](#values-from-outside).
- **The panel does not edit.** Adding, typing a value, renaming, searching, and making, renaming or ordering groups come with #22.
- **Only the extrude takes formulas.** The test cases that name a shell (R-PRM-002 TC-3, R-PRM-003 TC-4, R-PRM-004 TC-1 and TC-2) run
  with extrudes until there are shells.
- **One refusal more.** Deleting with "its value now" is refused, with the reason, when a plain number is used as a number in one place
  and as a length in other units in another: no single text would keep every size.
- **No history with a cache.** Features without a changed value are kept as they are, but there is no evaluator that rebuilds from the
  first changed feature on (R-PRM-003 C5). TC-3 therefore checks which features are replaced, not a cache.
- **ValueField** has no right-click menu (SCR-PARAM-02.I2), no measured values in brackets (S6), and does not open the question for a
  new name (S2, DLG-PARAM-01): an unknown name is an error for now. The model does not preview a result while typing (S1).
- **Places in the question.** A click highlights a feature. A use in another parameter highlights nothing: the panel does not
  show its rows as places yet (R-PRM-004 C7).
- **Two ways to write inches.** The field gives the other system in decimals, `0.75 in`; `LengthField` and the status bar still give
  fractions.
