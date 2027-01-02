---
title: The hint bar and the error coach
---

# The hint bar and the error coach

What the hint row says, the choices and reasons a tool can show, and how the coach explains a step that does not build, as the code on
`main` is built (#64, #140). It implements R-APP-016 (hints and first actions) on SCR-HELP-01, UXR-SHELL-001 C2 and UXR-SHELL-006, and
R-APP-017 (the error coach) on SCR-HELP-03 and FL-HELP-03, worded as UXR-HELP-002 asks; and guided mode, which is R-TYPE-013 (step cards)
on SCR-HELP-02, R-TYPE-014 (hints fade) on FL-HELP-01, and R-APP-023 (eccentric spacers and belt tension). All are part of A-HELP-1 and A-UI-1; the
coach tries sizes in the evaluator of A-EVAL-1.

## The hint row

There is one hint system: the hint row of the window (SCR-SHELL-02), which `WorkspaceFrame::showSelection()` fills from the
[workspace modes](window.md). The first mode that has a hint wins over the tool and the selection, and `ModelSelectionMode`, which joins
last, always has one. What this issue added to it:

- **The key of the tool.** While a tool is active, `GuidedHelp::hintOf()` ends its hint with " · " and the tool's shortcut, unless the
  hint already ends so: "Click a flat face or a plane to sketch on · Esc ends it · S". A view mode (Pan, Orbit) still says how to leave it
  instead.
- **First actions.** An empty project says "Press S, then click a plane or a face to start a sketch"; an empty sketch "Press L and click
  where a line starts, or pick another tool"; with a project open the selection hint is "Click to select · Drag turns the view · Option +
  drag moves it · Shift + drag for a box" (Alt on Linux and Windows), 87 characters, within the 90 that R-APP-016 TC-1 allows.
- **Choices (SCR-HELP-01.E2).** A mode returns up to three texts from `choices()`; the frame puts them as small buttons `hintChoice1`
  to `hintChoice3` right of the sentence and calls `choose(index)` on that mode when one is clicked. Choices show also when hints are off.
  The note on belt tension has one, "Twang test"; no tool asks a question there yet, and `hints_test` proves that with a tool of its own.
- **Empty panels (UXR-SHELL-006 C1).** Every text that says a panel, tree or list is empty is followed by " · " and what to do first:
  "No parts yet · Press S and click a plane to start one", "Nothing here yet · Put a part file in your library folder to add one".
- **Reasons (UXR-SHELL-006 C2).** `ValueField::recommend(formula, reason)` sets a recommended value and shows its one-line reason under
  it (`recommendedBecause`); the reason goes when the member types a value of their own.

The hint is not announced on its own yet (SCR-HELP-01.A1); the slow-preview note and F1 are not built.

## Guided mode

```mermaid
flowchart LR
  table["tool_guide.cpp<br/><small>steps, short forms, ends</small>"] --> tracker["StepTracker<br/><small>which step is done</small>"]
  modes["WorkspaceMode::hasPicked()"] --> tracker
  fields["Fields of the panel"] --> tracker
  tracker --> card["StepCard<br/><small>list or line</small>"]
  tracker --> hint["GuidedHelp::hintOf()<br/><small>full, short, none</small>"]
  counter["ToolUseCounter<br/><small>Settings::learnedUses()</small>"] --> card
  counter --> hint
```

**The steps are one table.** `tool_guide.cpp` has an entry for every tool of the register: its steps with a text of at most 60 characters,
what shows that a step is done, and what the short hint says at the end. All texts are translatable. A tool of one step has only a short
hint. `guided_mode_test` walks the register, so a tool without an entry fails it
([Adding a feature](adding-a-feature.md)).

**When a step is done.** Nobody presses a button for it; `StepTracker` looks at the tool after every change.

| A step about | is done | Examples |
|---|---|---|
| A pick | while the mode of the tool answers yes to `hasPicked()` with the name the step uses | the body to split, the two parts of a joint |
| A field | once the member has set a row that the step names, and the numbers in it can be used | the radius of a fillet, the kind of a hole |

So steps tick in any order, and a tick goes away with what it stands for. A value that HackCAD filled in and the member left alone keeps its step
open. That holds nothing up: no field or button looks at the card. A step whose fields do not show is left out, such as the size of a screw
for a plain hole; the steps are read again when a tool shows or hides the line around a field. Only the mode whose tool is on answers `hasPicked()`; all others say nothing.

**The card.** `StepCard` is the first thing in the properties. It shows the list, with ticks and the first open step in bold, or one line, "Step 2 of 3 ·
Choose the joint". The line stands in for the list once the tool is learned, and where the list would take more than a quarter of the height of the
panel, so that the fields are not pushed out of view. A click on the line opens the list. While an existing step of the history is changed there is no card. A screen
reader hears "Step 1 done. Step 2: …".

**What fades.** `ToolUseCounter` listens to the commands that `Project` runs, and keeps one count for each tool in the member's profile (key
`learnedTools`), never in the project.

| Uses before this one | Hint | Card, five steps or more | Card, fewer steps |
|---|---|---|---|
| 0 to 2 | Full, with the key | List | List |
| 3 to 5 | Short: the first open step | List | List |
| 6 or more | None | One line | None |

- All commands that one start of a tool runs are one use. When they are all undone as the next action the use is taken back, and redone it
  counts again. Changing an existing step counts too.
- The count is read when the tool starts. Help ▸ "Reset hints" sets all counts to zero, and those of the shapes typed in a sketch.
- After six uses a tool that still waits for a click it cannot go on without keeps the short hint: such a tool shows nothing else that says so.
- Questions, warnings, reasons under values and the error coach are no hints: they do not pass through here. With guided mode off only the hints that a mode
  needs show, in full, as before.
- No command and no document depends on any of this.

**Spacers and belts (R-APP-023).** `MotionHints` is a mode that speaks while no tool is on.

- *Eccentric spacer:* when the kit `v-wheel-kit-eccentric` was just inserted or is selected, `MotionPicture` turns a spacer until the wheel touches the
  rail. It plays twice and stays at the end; a click plays it again. With reduced motion it has the first and the last picture side by side. It is
  painted by code and not to scale: a real offset would be too small to see.
- *Belt tension:* when an idler end was just made, its step is selected or a face of its slot is clicked (found with the view `face_steps`), the
  hint has the button "Twang test". It opens the topic (`help_topic.cpp`) in a window beside the work; the command search finds it too.

Both are part of the app and fetch nothing. They fade by how often such a kit was inserted or such an idler made. The topic gives no frequency, because the
right note depends on the belt and its length. Its advice comes from the help pages of
[Prusa Research](https://help.prusa3d.com/article/adjusting-belt-tension-mk3-mk3s-mk2-5_112380) (the low note, pinching the belt) and the
[Voron project](https://docs.vorondesign.com/tuning/secondary_printer_tuning.html) (plucking; a belt that is too tight wears), both read on
2027-01-01. For turning the spacer no published source was found; the hint says what is common practice.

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
| `src/shell/workspace_frame.h` | The hint row: the choice buttons, the picture beside the hint, `showSelection()` |
| `src/shell/workspace_mode.h` | `choices()`, `choose()`, `besideHint()`, `hintFades()` and `hasPicked()` beside `hint()` |
| `src/shell/tool_guide.h` | The table of steps and short hints |
| `src/shell/tool_steps.h`, `step_card.h` | `StepTracker` and `StepCard` |
| `src/shell/tool_use_count.h`, `guided_help.h` | `ToolUseCounter`; `GuidedHelp`, which puts hint and card together |
| `src/shell/motion_hints.h`, `motion_picture.h`, `help_topic.h` | The two notes, the picture of the spacer, the topic on the twang test |
| `src/shell/value_field.h` | `recommend()` and the reason under the value |
| `src/shell/repair_state.h`, `repair_mode.h`, `repair_card.h` | `Coach`, `readCoach()`, the query, the fix and the card's coach rows |

| Test | What it checks |
|---|---|
| `coach.*` in `tests/core/coach_test.cpp` | R-APP-017 TC-1: a 4 mm fillet on a 3 mm plate and a 6 mm shell in a 10 mm cube; the fix builds, 0.5 mm more fails, within 1 s; a step that did not fail; an unknown failure with its later steps |
| `hints_test` | R-APP-016 TC-1 to TC-3: a hint of at most one sentence and 90 characters with its key for every built tool and every workspace; the hint moves on within 100 ms; empty texts with a first action, the reason under a value, three choices |
| `guided_mode_test` | R-TYPE-013, R-TYPE-014 and R-APP-023, TC-1 and TC-2 each: every tool of the register has steps; pins before the plane; seven fillets with one undone; a tool of six steps and one of three after six uses; a kit dropped on a rail, with less motion too; an idler, its slot and the topic, with no network request |
| `viewport_repair_test` | R-APP-017 TC-2 and TC-3: orbit and rename while the card is open, the fix and one Undo; "2 more after it", Edit, Suppress, Details |
| `screens_test`, `appearance_test`, `idle_test` | SCR-HELP-03 with the fix of the plate, at every scale and in every theme |

## Known limits

- **R-APP-016 C3:** `hints_test` reads the first hint of each tool, started with nothing selected; later states of a tool are checked by
  the tests of that tool.
- **SCR-HELP-01:** no coach line in the hint row (E3): the card opens instead and the status bar counts the steps to check. S4, I3
  and A1 are not built.
- **Step cards and fading** are for the tools of the register. The drawing tools of a sketch, the cuts of a milling job, the tools on a board page, those of a
  drawing and the panels of an assembly have neither.
- **Full hints** are still written in the modes, as translatable texts; only the steps and short forms are in the table (A-HELP-1 K1).
- **In a window below 1440 px** the properties open when something is selected, so a tool that starts with nothing selected shows its card only after the first click.
- **Measure** never changes the project, so it has no use that counts and its hint does not fade.
- **SCR-HELP-03:** pointing at the fix shows no preview (I2); with no size that builds there is no other button, only the advice in the
  cause (S1).
- **R-APP-017 C2:** sizes are tried for fillets, chamfers and shells; other steps get the cause and Edit, without a fix.
