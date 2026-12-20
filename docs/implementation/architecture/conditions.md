---
title: Conditions on features
---

# Conditions on features

How a yes/no parameter switches a feature on and off, as the code on `main` is built (#46). It implements R-PRM-012 (the
condition in the document and in the rebuild) and R-PRM-013 (the Condition row of the panels and the greyed step) on the screen
SCR-PARAM-04. A feature with the condition `magnets = yes` is built only while the parameter magnets is yes; otherwise it is passed
over as if it were suppressed, and keeps all its settings.

## From a pick to a greyed step

```mermaid
flowchart TD
  menu["Only when…<br/><small>a step's menu in the history</small>"] -->|"StepEdit::onlyWhen"| panel
  tool["A tool of a feature<br/><small>Extrude, Fillet, Hole, Pattern, Shell, Split, Fit, Revolve …</small>"] --> panel["ConditionRow<br/><small>the last row of the panel of every ModelOperationMode</small>"]
  panel -->|"another choice"| preview["the preview of the tool<br/><small>no ghost while the condition is not met</small>"]
  panel -->|"OK"| commands["add_… then set_condition<br/><small>one undo group</small>"]
  commands --> doc["core::Document<br/><small>Feature::condition</small>"]
  param["edit_parameter magnets no"] --> doc
  doc --> plan["eval::plan<br/><small>params::is_off: the step is suppressed, with off = magnets = yes</small>"]
  plan --> eval["eval::Evaluator<br/><small>steps that need it: not built, because Magnet holes is off</small>"]
  eval --> marks["readRebuildState · StepMark Off<br/><small>grey in the history and the model tree</small>"]
```

## In the document

| Field | Meaning | In the file |
|---|---|---|
| `Feature::condition` | Optional: the ID of a yes/no parameter and the wanted value | `"condition": {"parameter": "parameter-3", "value": true}`, left out when always built |

`set_condition` (`params/conditions.cpp`) takes `feature`, and `parameter` with `value` or neither (Always). It refuses a parameter
that is not yes/no with "A condition needs a yes/no parameter", and names a parameter that is not in the document. A condition is a
use of its parameter (`params::uses` with the field `condition`), so the parameter cannot be deleted without a replacement. On
`delete_parameter` with a replacement, `replace_conditions` moves the condition to the other parameter, or, replaced by its value,
takes it away and leaves the feature suppressed when the value did not meet it (R-PRM-012 C7).

## In the rebuild

`plan.cpp` asks `params::is_off` for each feature not suppressed by hand: a parameter with the other value, no value, or gone makes
the step `suppressed` with `off` set to the condition as text (`magnets = yes`). A feature suppressed by hand keeps an empty `off`,
whatever its condition says (C6). The evaluator passes the body on unchanged. A later step that is given a body or picks a face, an
edge or a sketch that only the step that is off made gets the state `not_built` with `because` set to that step's name, and is no
error: the body stays up to date (C4). The views carry it on: the rebuild view gives `off` and `because` per step, the history view
gives each step its `condition` (`parameter`, `value`, `text`, and `off` while it is off).

## In the window

- `ConditionRow` (`src/shell/condition_row.cpp`) is put by `ModelOperationMode::setUp` before the last row of every panel, the OK
  and Cancel row: a line, "Only when:" and the list `condition`. The list is filled when it opens, from the yes/no parameters of
  the project and of the part: Always, `magnets = yes`, `magnets = no` …, a separator and New yes/no parameter…, which asks for a
  name with DLG-PARAM-01 and adds the parameter to the project at once with the value yes. "Off at the moment" (S2) is shown above
  the row while the chosen condition is not met; the fields stay editable. "Only when:" keeps its width and the list gives way,
  ending a long choice in "…". Only the row of the panel on the screen carries the name `SCR-PARAM-04.E1`, so the screen check
  finds one.
- A new step: OK sends the `add_…` command and `set_condition` on the step it made, in one undo group. An earlier step opened again:
  another choice sends `set_condition` at once, so the preview and the history show it; Cancel undoes it, and OK keeps it.
- `rebuild_state.cpp` turns `off` into `StepMark::Kind::Off`, "Off: only when magnets = yes", read aloud as "off, only when magnets is
  yes", and `because` into "Not built, because Magnet holes is off". The step button draws an Off step in the placeholder colour,
  not struck through, and keeps it in its place; the model tree draws its row grey. A step suppressed by hand keeps the mark
  Suppressed, so the hover text tells them apart (R-PRM-013 C7).
- Only when… on a step's menu in the history opens the step in its tool and puts the focus on the list. It is disabled, with the
  reason as its tooltip, for a sketch and for a step type that has no panel (such as Push-pull), whose condition can be given only
  through `set_condition`.

## Tests

| Test | What it checks |
|---|---|
| `tests/core/condition_test.cpp` | R-PRM-012 TC-1 to TC-4: eight flat magnet holes off and on (volume, names), the chamfer that depends on them, suppressed by hand, refusal and replacement by value or by another parameter |
| `tests/shell/viewport_condition_test.cpp` | R-PRM-013 TC-1 (the row in every panel, also at 200 %), TC-2 (Only when on the pattern, preview, the greyed step and its hover text in the history and the tree), TC-3 (editing while off, Suppressed by hand) |
| `tests/shell/screens/param_condition.cpp` | SCR-PARAM-04 for the screen check and the pictures: the Magnet holes of a bin opened again while magnets is no |
| `tests/core/examples/params.h`, `tests/core/walks/params.h` | `set_condition` in the examples of the schema and in the walk of the module params |

## Known limits

- A step whose type has no panel (Push-pull, the steps of the tests) gets a condition only through the command.
- A parameter made with New yes/no parameter stays when the panel is cancelled; it is its own undo step.
- Cancel of an earlier step undoes the condition that was tried by one undo; another command sent meanwhile from elsewhere would be
  undone instead.
- Only when is on the menu of the history, not yet on the menu of the model tree.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-20 | The page: `set_condition`, the plan and the evaluator, the Condition row, the Off mark (#46) |
