---
title: The hint bar and the error coach
---

# The hint bar and the error coach

What the hint row says, the choices and reasons a tool can show, and how the coach explains a step that does not build, as the code on
`main` is built (#64). It implements R-APP-016 (hints and first actions) on SCR-HELP-01, UXR-SHELL-001 C2 and UXR-SHELL-006, and
R-APP-017 (the error coach) on SCR-HELP-03 and FL-HELP-03, worded as UXR-HELP-002 asks. Both are part of A-HELP-1 and A-UI-1; the
coach tries sizes in the evaluator of A-EVAL-1.

## The hint row

There is one hint system: the hint row of the window (SCR-SHELL-02), which `WorkspaceFrame::showSelection()` fills from the
[workspace modes](window.md). The first mode that has a hint wins over the tool and the selection, and `ModelSelectionMode`, which joins
last, always has one. What this issue added to it:

- **The key of the tool.** While a tool is active, `WorkspaceFrame::withKey()` ends its hint with " · " and the tool's shortcut, unless the
  hint already ends so: "Click a flat face or a plane to sketch on · Esc ends it · S". A view mode (Pan, Orbit) still says how to leave it
  instead.
- **First actions.** An empty project says "Press S, then click a plane or a face to start a sketch"; an empty sketch "Press L and click
  where a line starts, or pick another tool"; with a project open the selection hint is "Click to select · Drag turns the view · Option +
  drag moves it · Shift + drag for a box" (Alt on Linux and Windows), 87 characters, within the 90 that R-APP-016 TC-1 allows.
- **Choices (SCR-HELP-01.E2).** A mode returns up to three texts from `choices()`; the frame puts them as small buttons `hintChoice1`
  to `hintChoice3` right of the sentence and calls `choose(index)` on that mode when one is clicked. Choices show also when hints are off.
  No tool offers choices yet; `hints_test` proves them with a tool of its own.
- **Empty panels (UXR-SHELL-006 C1).** Every text that says a panel, tree or list is empty is followed by " · " and what to do first:
  "No parts yet · Press S and click a plane to start one", "Nothing here yet · Put a part file in your library folder to add one".
- **Reasons (UXR-SHELL-006 C2).** `ValueField::recommend(formula, reason)` sets a recommended value and shows its one-line reason under
  it (`recommendedBecause`); the reason goes when the member types a value of their own.

The hint is not announced on its own yet (SCR-HELP-01.A1); learned and known hints (R-TYPE-014), the slow-preview note, pictures in the
hint and F1 are not built.

## The error coach

```mermaid
flowchart TD
  fail["A step fails to build"] --> card["RepairCard (DLG-MODEL-01)<br/><small>title, cause, Edit, Suppress, Undo</small>"]
  card --> query["view coach<br/><small>read beside the window</small>"]
  query --> lost{"A face or edge lost?"}
  lost -->|yes| repair["The missing item of the card<br/><small>Pick an edge, Use this one</small>"]
  lost -->|no| size{"A size that builds,<br/>found in 0.9 s?"}
  size -->|yes| fix["Try 2.5 mm<br/><small>edit_&lt;type&gt;, one undo step</small>"]
  size -->|no| other["The cause ends with what else helps"]
```

The core's view `coach` (`src/core/history/coach.cpp`) takes a feature and answers:

| Field | What it holds |
|---|---|
| `state` | The step's state; the rest only for a failed one |
| `what`, `why` | "Fillet 1 could not be built." and the measured cause in plain words, such as the edge length and the radius; a failure the adapter calls `kernel_failure` gets a general explanation instead |
| `fix` | For a fillet or chamfer (the largest of its sizes) or a shell (its wall): the largest multiple of 0.5 mm, or of 1/32 in in an inch project, below the failing size that builds, with the text "Try 2.5 mm", the command `edit_<type>` and its arguments |
| `other` | What else helps, from the evaluator's advice; shown when there is no fix |
| `later` | How many later steps of the part do not build |
| `details` | The adapter's error and its text, such as "kernel_failure: BRep_API: command not done" |

The size is found by halving: each try builds a copy of the part cut off at that step with the new size, until the largest tidy size
that builds is found. The search stops after 900 ms, and then no fix is offered (R-APP-017 C3).

In the window the coach fills the card that already explains a failed step (`RepairCard`, DLG-MODEL-01): `RepairMode` reads `coach` for
the step on a thread of its own (a job that a newer one replaces), `readCoach()` (`repair_state.h`) turns it into a `Coach`, and `RepairCard::showCoach()`
shows the cause (until it answers, the card says what the rebuild said), "2 more after it", the first fix as the default button `SCR-HELP-03.E3` and the toggle Details (`SCR-HELP-03.E6`) with
the technical text under it. A click on the fix runs its command as one step that Undo takes back; when the step then builds the card
closes. Edit is enabled for a failed step too and opens its panel. The card is not modal: the view orbits and the tree renames while it
is open.

| File | What it does |
|---|---|
| `src/core/history/coach.cpp` | The view `coach`: cause, the largest size that builds, later steps and details |
| `src/shell/workspace_frame.h` | The hint row: `withKey()`, the choice buttons, `showSelection()` |
| `src/shell/workspace_mode.h` | `choices()` and `choose()` beside `hint()` |
| `src/shell/value_field.h` | `recommend()` and the reason under the value |
| `src/shell/repair_state.h`, `repair_mode.h`, `repair_card.h` | `Coach`, `readCoach()`, the query, the fix and the card's coach rows |

| Test | What it checks |
|---|---|
| `coach.*` in `tests/core/coach_test.cpp` | R-APP-017 TC-1: a 4 mm fillet on a 3 mm plate and a 6 mm shell in a 10 mm cube; the fix builds, 0.5 mm more fails, within 1 s; a step that did not fail; an unknown failure with its later steps |
| `hints_test` | R-APP-016 TC-1 to TC-3: a hint of at most one sentence and 90 characters with its key for every built tool and every workspace; the hint moves on within 100 ms; empty texts with a first action, the reason under a value, three choices |
| `viewport_repair_test` | R-APP-017 TC-2 and TC-3: orbit and rename while the card is open, the fix and one Undo; "2 more after it", Edit, Suppress, Details |
| `screens_test`, `appearance_test`, `idle_test` | SCR-HELP-03 with the fix of the plate, at every scale and in every theme |

## Known limits

- **R-APP-016 C3:** `hints_test` reads the first hint of each tool, started with nothing selected; later states of a tool are checked by
  the tests of that tool.
- **SCR-HELP-01:** no coach line in the hint row (E3): the card opens instead and the status bar counts the steps to check. S2 to S5, I3
  and A1 are not built.
- **SCR-HELP-03:** pointing at the fix shows no preview (I2); with no size that builds there is no other button, only the advice in the
  cause (S1).
- **R-APP-017 C2:** sizes are tried for fillets, chamfers and shells; other steps get the cause and Edit, without a fix.
