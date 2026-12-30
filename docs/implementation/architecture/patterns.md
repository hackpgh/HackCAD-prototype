---
title: Patterns, mirror and combine
---

# Patterns, mirror and combine

How Pattern, Mirror, Combine and the idler end work in the window and in the core, as the code on `main` is built (#43). They implement
R-FEAT-018 (copies in a line, a grid, a circle or along a path), R-FEAT-019 (a linked mirror), R-FEAT-020 (an idler end from a mirrored
motor mount) and R-FEAT-035 (joining, cutting and intersecting bodies) on the screen SCR-MODEL-11. They are built like the other model
tools of [Extrude, Revolve, Sweep and Loft](model-tools.md) and [Holes and threads](holes.md): a `ModelOperationMode` with a panel and a
live ghost, one command, one step that is rebuilt as [Rebuilding the model](rebuilding.md) says.

## From a click to a step

```mermaid
flowchart TD
  pick["Click on a body, or the selection when the tool starts"] --> mode["PatternMode<br/><small>tools pattern (P), mirror, combine</small>"]
  mode --> panel["PatternPanel<br/><small>the rows of the tool that is on</small>"]
  mode --> ghost["PreviewGhost<br/><small>blue; amber with a check; red when it cannot be built</small>"]
  panel -->|"Enter or OK"| cmd["add_pattern · add_mirror · add_combine"]
  cmd --> doc["core::Document<br/><small>a step pattern-N, mirror-N or combine-N</small>"]
  doc --> worker["eval::Worker<br/><small>model_patterns.cpp, model_mirrors.cpp, kernel/motion</small>"]
  menu["Insert › Make this an idler end…<br/><small>view idler_offer</small>"] --> idler["add_idler_end"]
  idler --> doc
```

One mode serves the three tools: the panel shows the rows of the one that is started. A body that is selected when the tool starts is
taken as its item; otherwise a click on a body picks it. Combine takes the first body clicked as the one that is kept and every further
body as the others; a second click on one takes it away. Enter or OK sends one command and selects the new step; Esc or Cancel sends
nothing.

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `pattern_mode.h` | `PatternMode`: the tools `pattern` (key P), `mirror` and `combine`, listed once in `buildModes()` (`workspace_modes.cpp`). Picks bodies from clicks and the selection, hands the panel's arguments to the ghost through `preview()`, and says in the hint what is still needed. Owns the action "Make this an idler end…" (E11), which `StartWindow::showTools()` puts into the Insert menu only in the Model workspace with the model's own tools; it asks the view `idler_offer` whether the selected body is a mirrored motor mount, and is grey with "Works on a copy of a motor mount" when not (S5) |
| `pattern_panel.h` | `PatternPanel`: Items (E1), Kind (E2: Linear, Circular, and Along path grey for now), two directions with count, spacing and Fit evenly (E3, E6; Direction 2 off until ticked), the circle's axis, count and angle (E4), Merge into one body (E7), the mirror plane with an offset, a body's middle across X, Y or Z, or a flat face (E8), Keep linked (E9), the combine rows (E10) and the idler's slot length. `total()` says what will be made: "3 by 2, 6 copies" (A1), "1 copy" (S2), "0 copies: the original goes too" (S1). Built on `operation_panel_parts.h` |
| `model_operation_mode.h` | `faceName()` moved here from `ExtrudeMode`, shared by Extrude and Mirror; `added()` is called after the step was added, which Mirror uses to send `edit_mirror` with `keepLinked` false when Keep linked was taken off (a second undo step) |
| `tool_words.cpp`, `pictures_tools.cpp` | The words and the picture of `mirror`: its card says "Copy to the other side", the command search "Makes a matching copy on the other side" (R-FEAT-019 C6) |

Mirror is on the print3d, machining and woodworking toolbars after Pattern (`data/profiles/*.json`, `data/catalogue.json`).

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/pattern_commands.h` | The module `patterns`: `add_pattern`, `edit_pattern`, `add_mirror`, `edit_mirror`, `add_combine`, `edit_combine`, `add_idler_end`, `edit_idler_end`, and the view `idler_offer`. The commands are made with `add_step()` and `edit_step()` of `shape_commands.h`. `edit_mirror` with `keepLinked` false stores the copy as it is now, so it no longer follows (R-FEAT-019 C5): the shape as the mirror made it, so that a pattern after it on the same body is not made twice, and of an inserted part [what it is](inserting-parts.md#copies-r-lib-015). `keep_shape()` makes what is kept (text and face names) and refuses when the text cannot be read back; the reader is a parameter so that a test can make it fail (C8) |
| `eval/model_patterns.h` | The steps. `pattern()` repeats a whole body (`items` `body`) or what steps before it on their body did (`items` `steps`: `pieces_of()` takes what each step added and took away, `with_copy()` does it again at each place). Counts from 0 to 1,000 per direction and 10,000 in all, else `bad_count`; 0 leaves an empty body, which is no error; Fit evenly spreads the copies with equal gaps at both ends; a circle of less than 360° has copies at both ends; `skip` leaves copies out by their place. Copies of steps that touch nothing are counted and the step is built with the check "2 copies do not touch the part."; merged copies of a body that do not touch stay separate with "These bodies do not touch, so they stay separate." `motor_footprint()` finds a bore of about 22 mm with four M3 holes on a 31 mm square |
| `eval/model_mirrors.cpp` | `mirror()`: about a plane of the project at an offset, a flat face, or the middle of a body across an axis, found from its box each time it is built (R-FEAT-019 C2). A mirror of a body is a body of its own (`mirror-N`); one of steps goes onto their body. `idler_end()` fills the bore and the screw holes of the copy and cuts one slot centred on the shaft along the belt, M5 and 10 mm by default (R-FEAT-020). `combine()` joins, cuts or intersects; the first body keeps its ID, the others become part of it unless they are kept; refusals `bodies_do_not_touch`, `touches_on_edge_only`, `nothing_left` (R-FEAT-035) |
| `kernel/motion.h` | Rigid motions and mirrors (`shifted`, `turned`, `mirrored`, `then`), moving a shape with what its faces were, the holes of a body by their axes, and a shape kept as text for an unlinked mirror, read back by the [checked reader](kernel.md#shapes-kept-as-text). Open CASCADE stays inside `kernel/` |

When what is repeated or mirrored is an inserted library part, its holes in the bodies it touches are repeated too
([Inserting library parts](inserting-parts.md#copies-r-lib-015)).

The faces of the copies are named by the step and the copy, `pattern-1/2,1/…` by the place in the grid, so names do not change when
a pattern grows; a mirror has the one copy `1` ([Naming](naming.md)).

## Tests

| Test | What it checks |
|---|---|
| `pattern_test` | R-FEAT-018 TC-1 to TC-5, counts of 0 and 1, the names of the copies |
| `mirror_test` | R-FEAT-019 TC-1, TC-2 and a mirror of steps about a plane; R-FEAT-020 TC-1 and the refusal without a footprint; R-FEAT-035 TC-1 to TC-3 |
| `viewport_pattern_test` | In the window, also at 200 %: a grid with A1, counts of 0 and 1 (S1, S2), merged copies apart (S4), a mirror across a plane with Keep linked off, Combine with a cut, and the idler end grey on a box and enabled on a motor mount (R-FEAT-020 TC-2) |
| `picture_toolbar_test` `mirrorSaysWhatItDoes` | R-FEAT-019 TC-3 |
| `screens_test` | SCR-MODEL-11 in the mockup's state and in circular, mirror and combine (`tests/shell/screens/model_pattern.cpp`) |

## Not built yet

- Along path in the panel (E5): the core does it, the list item is grey and says so.
- The dots on the copies that switch one off (I2): the core takes `skip`, the window does not offer it.
- The history does not mark a step of 0 copies (S1); the panel says it.
- Steps as items in the window, and mirroring a whole part at once (R-FEAT-019 C1): the API takes steps; a part is mirrored body by body.
- Fit evenly over a picked edge or the inside of a body (E6): the length is typed, from the origin.
- A pattern of holes from a part (SCR-MODEL-08 E8): `add_pattern` with `items` `steps` can do it; the Hole panel does not offer it yet.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-18 | The page: Pattern, Mirror, Combine and the idler end (#43) |
| 2 | 2026-12-21 | The kept shape of an unlinked mirror is checked when it is read (#306) |
| 3 | 2026-12-25 | The holes of a repeated library part are repeated with it (#66) |
| 4 | 2026-12-30 | An unlinked mirror keeps what it is a copy of, and its own shape without the steps after it (#347) |
| 5 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area |
