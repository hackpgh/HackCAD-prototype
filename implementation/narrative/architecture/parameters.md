---
title: Parameters and formulas
---

# Parameters and formulas

How a value gets a name and a formula, what a name means where, how changes spread, how values go from project to project, and the
windows for it. It realizes the project and part scopes of A-PRM-1, keeps each parameter as M-PRM-1 and implements R-PRM-001, R-PRM-002, R-PRM-005, R-PRM-007, R-PRM-011
and, in part, R-PRM-003, R-PRM-004, R-PRM-006 and R-PRM-008 to R-PRM-010, with the screens SCR-PARAM-01 (without the Variants tab),
SCR-PARAM-02, DLG-PARAM-01, DLG-PARAM-02 and DLG-PARAM-03.

## Files

| File | What it does |
|---|---|
| `src/core/params/expression.h` | Reads a formula and works it out: numbers with or without a unit, names, `+ - * /`, a leading minus, parentheses. Says what is wrong and at which character. Written for this project, so there is no library. |
| `src/core/params/parameters.h` | All parameters of a model: their order, loops, uses (also the [conditions](conditions.md) of features), and `settle()`, which works out what a change reaches |
| `src/core/params/conditions.h` | `set_condition`, `is_off`, and what a deleted parameter does to the conditions on it ([Conditions on features](conditions.md)) |
| `src/core/params/names.h` | Scopes: what a name in a formula means, and the values from outside |
| `src/core/params/commands.h` | The commands for parameters, the printer and the stock, and formulas in the settings of features |
| `src/core/params/edits.h` | What these commands share: names that are allowed, rewriting formulas, and finding places that a change would misread |
| `src/core/params/sets.h` | Sets as text: writing, looking at and adding them |
| `src/core/params/sizes.h` | Which fields of a feature a formula can give (the `sizes` that its type states in `eval::registry()`, and the dimensions of a sketch), what people call them, and a feature with new sizes |
| `src/core/params/reuse.h` | One parameter for sizes that exist, and the order and groups of parameters |
| `src/core/sketch/sizes.h` | Formulas in the arguments of the commands and views of a sketch |
| `src/core/params/views.h` | The views `parameters` and `expression` of `hc_query`, with values in the project's units |
| `src/shell/parameters.h` | Reads both views for the windows |
| `src/shell/value_field.h` | `ValueField`, SCR-PARAM-02: [the one field for values](#the-value-field) |
| `src/shell/name_list.h` | `NameList`: the names offered while one is typed. Any text line can have it |
| `src/shell/uses_popup.h`, `popups.h` | `UsesPopup`: the other unit and the other uses of a value, as a popup or a menu; and popups that leave the keys to the field |
| `src/shell/new_parameter_dialog.h` | `askForNames()` for new names in a formula, `askForName()` for Make parameter: DLG-PARAM-01 |
| `src/shell/value_dialog.h` | `askForValue()` and `changeParameter()`: a small dialog with one value field, where a value has no field of its own |
| `src/shell/sketch_sizes.h` | `SketchSizes`: popup, menu and double-click of the [sizes in a sketch](sketch-rules.md#sizes-with-names) |
| `src/shell/value_in_place.h` | `ValueInPlace`: a value field [on the label of a size](dimensions.md#typing-on-the-label) |
| `src/shell/delete_parameter_dialog.h` | `DeleteParameterDialog`, DLG-PARAM-02, and `deleteParameter()`, which asks only when it has to |
| `src/shell/parameters_panel.h` | `ParametersPanel`, SCR-PARAM-01: its buttons, menus, search and messages |
| `src/shell/parameters_tree.h` | `ParametersTree`: the rows and headings. It changes nothing in the project |
| `src/shell/parameters_editor.h` | `ParametersEditor`: the fields in the rows, and the commands they send. `readyFor()` is the start of editing a value or a name: the row before is finished, and the parameter is there and chosen |
| `src/shell/paste_parameters_dialog.h` | `PasteParametersDialog`, DLG-PARAM-03, and `pasteParameters()` |
| `src/shell/lock.h` | The padlock beside values that cannot be changed here |

## From a typed text to a body

```mermaid
flowchart TD
  field["ValueField"] -->|"each key: view expression"| read["read_expression()"]
  read -->|"value, or reason and place"| field
  field -->|formulaChanged| host["The panel around it"]
  field -->|"a new name, after Enter"| ask["askForNames()"]
  ask -->|"names with values, or nothing"| field
  host -->|"one command, with create"| command["params::commands()"]
  command -->|"wrong name, kind, loop"| refused["refused, nothing changed"]
  command --> settle["settle(): what depends on it, in order"]
  settle --> model["New Model<br/><small>shares all that stayed</small>"]
  model --> body["Bodies of the features that changed"]
```

- **What is kept.** A parameter has an ID, name, formula, kind, scope (`document` for the project, or the ID of a part), group, its place in the list, and `typed`, the
  unit that its plain numbers count in. `exposed` marks a setting that other parts may read. `last` is the last value of a formula that
  has none now. Files from before there were part scopes hold only `document` and open unchanged. A feature keeps `formulas` beside its `params`. The value of a parameter is not in the file;
  it is worked out when the file is opened.
- **A fraction with a unit is one number** (R-PRM-001 C5, #29). `1/2 in` and `-3/8 in` are read as 12.7 mm and −9.525 mm before anything else; `1 1/2 in` is 38.1 mm. With spaces round the stroke, `3 / 2 in`, it is a division of a plain number by a length and refused.
- **A size that may be below 0.** The extrude's offset and the distances of its One side and of a push-pull are `either_way` in the registry of steps: a minus there is the other direction, not a wrong value.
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
- **New names in one step.** The view `expression` gives the names that stand for nothing as `unknown`. Each command that takes a formula
  takes `create` too: parameters, with name, formula and kind, that it makes first. Both are one undo step, and when the command is
  refused none of them exists. The shell makes a parameter in no other way from a field.
- **Sizes of a sketch.** `Feature::formulas` holds the formula of a dimension under the ID of its rule. The commands `add_rule`, `change_rule`,
  `draw_shape` and `edit_sketch` take a formula wherever they take a number. When a parameter changes, the sketch is solved with the new
  sizes. A drawing that cannot follow keeps its shape beside the new sizes, and its sketch says that they conflict. A dimension that goes away or only measures loses its formula.
- **One parameter for sizes that exist.** `use_parameter` lets a new or an existing parameter give several sizes. They must be of one kind and equal;
  the view `shared_size` says beforehand why they cannot share one, in the same words.
- **Order and groups.** `arrange_parameters` puts parameters of one scope in a group, before another one, or both. Order never changes a value.
- **Deleting with a replacement** puts the value with its unit (`2 mm`), or another name, into every formula, in one undo step.

## What a name means

A formula is kept as text with names, not with IDs. `Names` in `names.h` says what a name stands for, in this order:

1. a parameter of the part that the formula is in;
2. a parameter of the project.

| Written | Means |
|---|---|
| `printer.slip` | a value of the project's printer |
| `stock.thickness` | a value of the stock of the part that the formula is in; in a formula of the project, that of the project's stock |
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
    The printer picker sends `set_printer` with the nozzle and the gaps of the printer's profile ([Printers and the bed check](printers.md), #48). [Lumber and sheet goods](stock.md) are chosen with `use_stock` (#73); only tests
    send `set_stock`. Nothing is made up in their place: a formula with `printer.slip` in a project without a printer is an error that says so
    ("No printer is chosen"). The link "From ..." of a value of a stock opens that stock in the properties (R-PRM-010 C7).

## Sets

A set is text on the clipboard. `parameter_set` writes the chosen parameters and, as plain values, those that they use but that were not
chosen. Units are written out, so a set from a project in inches keeps its sizes. `parameter_paste` takes the same arguments as the
command `paste_parameters` and tells what it would do: each name is `new`, `same` or a `clash`.
A name that a copied formula uses and the project has means the project's parameter, and the view names each of them under `used`.

Nothing is overwritten without a choice: for a clash the command keeps the project's value unless `choices` says `theirs` or `new` with
another name. All goes into the project scope, in one group and one undo step.

HackCAD brings one set of its own, Gridfinity (R-LIB-010 C4): `grid` = 42 mm, `unit_h` = 7 mm, `r_cell` = 4 mm and `base_h` = 5 mm.
`builtin_set()` (`src/core/params/sets.cpp`) writes it as set text, and `parameter_paste` takes `{"set": "Gridfinity"}` in place
of a text, so it goes through the same paste and dialog (DLG-PARAM-03) as a copied set: a parameter of the same name is kept and
listed (C5), and the rest is added in one undo step. The panel's menu has Add the Gridfinity set… and Make template…, which opens
the Publish dialog ([The space library](space-library.md#the-publish-dialog)).

## The panel

`ParametersPanel` lies over the 3D view at its left edge and keeps off the buttons at the right. The button Parameters in the tool bar
opens and closes it; another tool or a sketch closes it. It is a child of the view, and the view deletes it.

- **One row at a time has fields.** They stand over the cells and are not in them, because the list is made anew whenever the project
  changes, and what is being typed has to outlive that. `ParametersEditor` puts them where the row is after each change.
- **What is typed is never lost** (R-PRM-005 C11). A text without a value stays in its row with the reason, and no other row opens until it
  is corrected or left with Esc. It also stays when the panel closes and opens again, and when the project changes in another way.
  When its parameter is deleted, or another project opens, the message below the list gives the text.
- **Keys.** Enter in a new row goes from the name to the value, then makes the parameter and opens the next empty row. Tab goes to the next field or
  row. The first Esc leaves the row, the next one closes the panel. F2 renames, Alt with ↑ or ↓ moves a row; all of it is in the menu too.
- **Yes and no** typed as a value gives a row with a switch.
- **Groups** with nothing in them exist only in the list while the panel is open, because the project keeps a group as a word at each parameter.
- **Going to a use.** `Project::showPlace()` asks for it, from a popup, a menu or the question before deleting, and `ParametersMode` answers: it shows
  the row of a parameter, the rule of a sketch or the body of a feature. Over an open sketch it asks for a parameter's value in a small dialog, so the sketch stays open.

## The value field

`ValueField` is the only control for values: in the panel, at the pointer while somebody draws, and in the dialogs. [Window and
projects](window.md#a-field-for-a-value) says how a new dialog gets one.

- **At rest** it shows a number, or `wall = 2 mm` for a value that comes from a parameter. The name and the equals sign say it; the purple
  only repeats it. After half a second under the pointer a popup gives the size in the other unit and the other uses.
- **While somebody types** it offers the names that begin with the word at the cursor, then those that have it anywhere (`=` offers all), and writes
  the result below. ↓ and ↑ choose, Tab or Enter takes the chosen one, Esc closes the list. The list is a window of its own that never takes the keys, and
  follows the line.
- **A text without a value** stays, gets a red border, the place marked and the reason below; the former formula stays in use.
- **A name that nobody has made** is a mistake like any other until Enter is pressed (R-PRM-006 C10). Then DLG-PARAM-01 asks for its value.
  Leaving the field makes nothing. Where a new name cannot help, as with a wrong kind, nothing is asked.
- **The menu** (right-click) has Make parameter, Change ‹name›, Show uses and the entries for text. Make parameter is disabled, with the
  reason, while the value is a name already or the text is not in use yet. A double-click on `wall = 2 mm` changes `wall` everywhere and says in how many places.

`formulaChanged` comes only for a formula that has a value of the right kind. The host sends the command and calls `refuse()` with the reason when
the project does not take it. `setOwner()` with the ID of a parameter makes the field follow that parameter. With the ID of a feature it
only keeps that place out of the list of other uses; the host then calls `setFormula()` itself.

**Speed with 200 sizes that use one parameter**, optimised, on an Apple silicon Mac: the view `expression` for one key 0.01 ms, the view `parameters` 0.4 ms, a new value for all
200 sizes of a sketch 2.7 ms, its rules in words 13.7 ms. In the panel, opening takes 12 ms, the slowest key 6 ms and Enter 34 ms. `manyValues` in
`parameters_edit_test` prints the last three.

## Debugging

- `hc_query` with `parameters` gives every formula, value and use. With
  `{"formula":"wall * 2","kind":"length"}` the view `expression` gives what a field would show.
- `params_deep` runs on a thread with a stack of 512 KB (`tests/core/small_stack.h`), where recursion without a limit ends the
  program on every system. Use it for any new code that follows a formula or a chain.
- Tests: `params_*` in `core_tests` (`params_scopes`, `params_sources`, `params_sets` and `params_sizes` for what is above), `value_field_test`,
  `new_parameter_test` (new names, Make parameter), `viewport_names_test` (names in a sketch, needs a graphics device),
  `parameters_edit_test` (typing in the panel), `delete_parameter_test`, `parameters_panel_test`, `paste_parameters_test`, `closing_test` for the order of deletion, and the screens in
  `screens_test`.

## Known limits

- **No template values.** They wait for parts made from templates (R-PRM-009 C1). Variants are on a [page of their own](variants.md).
- **No values from a filament:** `stock.` gives the sizes of the lumber or sheet of a part only (R-PRM-010 C2).
- **The link from a value of the printer** to its profile is disabled (R-PRM-010 C7): a profile has no place of its own in the window. The
  printer is chosen in the printer picker. See [Values from outside](#values-from-outside).
- **Not every number takes a formula.** The number of sides of a polygon takes none. The test cases that name a shell (R-PRM-002 TC-3, R-PRM-003 TC-4,
  R-PRM-004 TC-1 and TC-2) run with extrudes, as they were written before [Shell](shells.md) was built.
- **One refusal more.** Deleting with "its value now" is refused, with the reason, when a plain number is used as a number in one place
  and as a length in other units in another: no single text would keep every size.
- **From the first changed step on** (R-PRM-003.C5) is the work of the [evaluator](rebuilding.md): a changed parameter computes only the steps whose values it changes, and those after them. TC-3 checks both with extrudes.
- **A preview of the model** while somebody types is there only for a shape that is being drawn (R-PRM-006 C3).
- **Going to a use** selects the body of an extrude. Its field in the Extrude panel is not opened by it yet (R-PRM-008 C3).
- **Offset with a formula.** The copy goes to the side that a positive number means; a formula that comes to less than 0 is refused.
- **Remove group** means taking its parameters out of it; none is deleted.
- **Two ways to write inches.** The field gives the other system in decimals, `0.75 in`; `LengthField` and the status bar still give
  fractions.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The entity that a parameter is kept as (audit, #402) |
