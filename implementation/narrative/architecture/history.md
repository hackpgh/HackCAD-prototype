---
title: The history of a part
---

# The history of a part

How the steps of a part are listed, rolled back, switched off, moved and deleted, as the code on `main` is built (#32). It realizes
R-HIST-008, R-HIST-009 and parts of R-HIST-006 and R-HIST-010 on the screens SCR-MODEL-02 (the history bar) and DLG-MODEL-01 (Suppress in the card);
what is not met is listed at the end.

## In the document

A part keeps where its rollback bar stands, and a feature whether it is switched off (`src/core/model.h`):

| Field | Meaning | In the file |
|---|---|---|
| `Part::marker` | How many features are built; none when the bar stands at the end, never the number of the features | `historyMarker` of the part, left out at the end |
| `Feature::suppressed` | Switched off: it keeps all its settings and passes on what it is given | `suppressed: true` of the feature, left out when on |

- **Only the steps before the bar are built.** `plan_of()` (`eval/plan.cpp`) leaves out every feature from `marker` on; the steps before it come from the
  cache as always ([Rebuilding the model](rebuilding.md)).
- **New steps go in at the bar.** `append()` of `project_commands.h`, which every command that adds a feature uses, puts it at the bar and moves the bar
  behind it. `delete_feature` keeps the bar after the same step, and at the end when no step is left behind it.
- **A step that is switched off** is planned with `suppressed`; the evaluator gives it the state `suppressed`, passes its input body on unchanged, and
  a step that takes a face, an edge or a sketch from it fails with "… Extrude 1 is suppressed." (`model_reads.cpp`, `evaluator.cpp`).

## The module `history`

`src/core/history/` is one module of the core (one line in `src/core/modules.cpp`), with its examples in `tests/core/examples/history.h` and its walk in
`tests/core/walks/history.h`.

| Command | Arguments | What it does |
|---|---|---|
| `roll_back` | `part`, `at`: a step ID, `start` or `end` | Puts the bar after that step; one undo step |
| `suppress_steps` | `features`, `suppressed` | Switches the steps off or on again, all in one undo step |
| `move_steps` | `features`, optional `before` (else the end) | Moves the steps of one part, in their order; refused when a step would come before one it needs, with the reason "Push-pull 1 needs a face made by Extrude 1". The bar stays after the step it stood after |

| View | Arguments | Answer |
|---|---|---|
| `history` | none | The parts, each with its `marker` and its steps: `id`, `type`, `name`, `suppressed`, `free` (a sketch that is not fully defined, and the first step built on it), its key value (`field`, `mm`, `formula`), and `needs`: the steps it needs and what it takes from each, in words |
| `history_move` | as `move_steps` | Whether `move_steps` would take the move, and why not; the timeline asks it while a step is dragged |

What a step needs (`needs_of()`) is read from its settings, not from a built shape: a sketch or plane by its ID, a face or edge by the step whose name it
carries, a body by the steps that made it. So the list is the same in any order of the steps and while some are not built, and the refusal of a move does
not wait for a rebuild. `every_swap_agrees_with_the_needs` (`tests/core/history_test.cpp`) swaps every pair of steps once and compares the answer with
the list.

## The timeline in the window

`src/shell/timeline.h/.cpp` is the history bar (SCR-SHELL-02.E11, SCR-MODEL-02); it was part of `model_tree.cpp` before #32. It reads the view `history` on
every change of the project and shows the steps of one part: the one chosen in the tree, or the part of what was selected, and else the part where the
work goes on (a new part, or one that got a new step).

| On the bar | What happens |
|---|---|
| Click a step | `roll_back` to it, and what it made is selected; later steps are faded (opacity 0.45) and the hint bar says "New steps go here · Roll to end to see the finished part" |
| The bar | A handle of 4 × 22 px after the last built step, dragged between the steps; "Release to build up to Extrude 1" while it moves |
| Roll to end | A small button ⇥ just after the bar, shown only while the part is rolled back |
| Drag a step | A thin insertion mark follows; it is red where `history_move` refuses, and the hint bar says "It cannot go here: Push-pull 1 needs a face made by Extrude 1"; releasing there changes nothing |
| Right-click | The menu SCR-MODEL-02.E9: Edit, Rename, Suppress or Switch on, Only when… (disabled: not built yet), Roll back to here, Delete |
| Rename | A field over the name; Enter keeps the new name, Esc or a click elsewhere the old one |
| Delete a step others use | "Push-pull 1 uses Extrude 1. Delete it anyway?" with Delete, Suppress instead and Cancel (I7) |
| Hover | Small link marks on the steps that need the hovered one (E8) |
| A sketch that is not fully defined | A blue dot on it and on the first step built on it, tooltip "Sketch 1 is partly free" (E5) |
| Keys (A1) | Left and Right go between the steps, Enter edits, Space switches off or on, Ctrl or Cmd with Left or Right moves the step |

Suppress and move take all chosen steps with them when the step is one of them (`chosenWith()`), as one change; Delete takes one step. A switched-off step is grey with its name
struck through, tooltip "Suppressed · right-click to switch on". A change the core refuses leaves its reason in the hint bar until the next change of the project.

`HistoryMode` (`history_mode.h/.cpp`) is a workspace mode that only speaks for the timeline: its hint is `Timeline::hint()`, said also with hints off while
something is dragged or a change was refused. It is the smallest example of a mode that has nothing but a hint.

Suppress in the card of a failed step (DLG-MODEL-01.E5) is enabled now: `RepairMode::suppress()` sends `suppress_steps` for the step, and the card goes when
the rest builds.

## Tests

| Test | What |
|---|---|
| `tests/core/history_test.cpp` | R-HIST-008 TC-1 (as three steps: sketch, extrude, push-pull), TC-2, V1; R-HIST-009 TC-1, TC-2 and V1; the bar through a file and the view |
| `tests/shell/timeline_test.cpp` | The bar in the window: empty part, click, insert at the bar, dragging the bar, suppress, refused and made moves, keys, delete with I7, the dot and R-HIST-008 TC-3, the menu |
| `tests/shell/viewport_repair_test.cpp` | `suppressSkipsIt`: Suppress in the card |
| `tests/shell/rebuild_test.cpp`, `workspaces_test.cpp` | The marks and the selection on the timeline, which shows one part at a time |

## Known limits

- **Not built from SCR-MODEL-02:** the tool icons of the steps (E1), step pictures, the hover preview and Split view (E2, E6, E7, S7, I2, I6, #33),
  editing an earlier step with its amber frame (S6, I3 for steps other than sketches, I4, #34); a double-click on a step other than a sketch only shows where
  it is.
- **Fillet, pattern, shell and hole do not exist**, so the tests use sketches, extrudes and push-pulls where the test cases name them.
- **R-HIST-006:** a picked part is not checked to exist before the step, and while picking the view shows the whole model, not the part just before the step.
- **R-HIST-010:** no search for a working value, no chamfer in place of a fillet; Edit in the card stays disabled.
- **R-HIST-016 and R-HIST-017** (the pause before a rebuild, a rebuild when the pointer is let go in a large part, Result / At this step, the dashed outline)
  belong to #35.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-17 | The page, as built (#32) |
