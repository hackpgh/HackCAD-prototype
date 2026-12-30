---
title: Split and two-part enclosure
---

# Split and two-part enclosure

How the Split tool works in the window and in the core, as the code on `main` is built (#44, #137). It implements R-FEAT-021 (split a
body with pins, dovetails or screw bosses), R-FEAT-022 (a two-part enclosure in one go) and R-FEAT-034 (a lip and groove on two
bodies that are already apart) on the screen SCR-MODEL-10, and is built
like [Shell and draft](shells.md): a `ModelOperationMode` with a panel and a live ghost, one command, steps that are rebuilt as
[Rebuilding the model](rebuilding.md) says. Split is an own tool of the 3D print type and is in command search, also as "dovetail",
"screw boss", "lip", "groove" and "two-part enclosure".

## From a click to a step

```mermaid
flowchart TD
  start["Split<br/><small>toolbar, command search; a selected body is taken</small>"] --> mode["SplitMode<br/><small>a ModelOperationMode</small>"]
  pick["Click on a body or a flat face<br/><small>region_pick.h</small>"] --> mode
  mode --> panel["SplitPanel<br/><small>Make: Split a body, Two-part enclosure, Lip on a split<br/>a lip on a split or between two bodies</small>"]
  mode --> ghost["PreviewGhost<br/><small>the back half; red with the core's reason</small>"]
  panel -->|"Enter or OK"| cmd["add_split, add_enclosure or add_lip"]
  cmd --> doc["core::Document<br/><small>split-N; or shell-N, split-N, lip-N in the group Two-part enclosure</small>"]
  doc --> worker["eval::Worker<br/><small>model_splits.cpp, model_lips.cpp, split_layout.cpp, kernel split.cpp</small>"]
```

The tool takes the body selected when it starts, or the body of the next click. Its offset starts in the middle of the body along the
chosen plane, and the height of an enclosure's split half way up; a size that was typed stays when the plane changes. With "A flat
face…" the next click picks the face to split along. Join with is one of None, Alignment pins (3 by default), Dovetails (2) or Screw
bosses (2, M2 by default; M2, M2.5, M3, M4). The clearance shows "Slip fit of the printer" until a value is set, and then sends it.
A two-part enclosure takes a wall, the height of the split and the half that carries the lip; a lip on a split takes the split, the
wall and the half. Its list of splits ends with "Two bodies you click": the Wall and Lip on rows give way to a Bodies row
("Lip on … · groove in …"), the first body clicked or selected gets the lip, the second the groove (a third click replaces the
second), and the hint bar asks for each in turn. Enter or OK sends one command, so one undo step; Esc or Cancel sends nothing. A split or a lip opened again from
the history comes back in the same panel (`opens()`, `replace_step`); the shell of an enclosure opens in the Shell tool.

What is said to screen readers names the result: "Two-part enclosure added: Front shell and Back shell", "Split 1 added: the body is
in two halves", "Lip 1 added: the lip on one body, the groove in the other".

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `split_mode.h` | `SplitMode`: the tool `split`. Keeps the body and its part, puts the cut in the middle of the body from the scene's bounds (`placeMiddle()`), picks a body or a flat face by a click, and builds the command; for a lip the part is the split's, or that of the body with the lip; `lipBodies()` keeps the two bodies of a lip between bodies. `ModelOperationMode::commit()` waits for the last feature an enclosure adds, `lip-N`. Listed once in `buildModes()` (`workspace_modes.cpp`) |
| `split_panel.h` | `SplitPanel`: the Make choice (I1, object name `splitMake`), plane or face and offset (E2), Join with (E3), How many and the screw (E4), the clearance (E5), wall (E6), split at height (E7), lip on (E8) and the split for a lip or "Two bodies you click" (E9, `betweenBodies()`, `setLipBodies()`); rows are shown by kind (`showRows()`). `setMiddle()` replaces only a field that still shows the middle put last and was not typed in. Who changes Make while typing in a field that the other kind hides goes on in its first field (`enter()`). Built on `operation_panel_parts.h` as the other panels are |
| `tool_words.cpp`, `pictures_tools.cpp` | The words and the picture `tool-split` |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/split_commands.cpp` | The module `splits`: `add_split`, `edit_split`, `add_lip` (on a `split`, or between a `lip` and a `groove` body), `edit_lip` and `add_enclosure`, which runs `add_shell` without an opening, `add_split` at the height with the halves named Front shell and Back shell, and `add_lip`, all with `group` "Two-part enclosure", as one command and one undo step. A wall whose lip would be thinner than the nozzle is refused with the smallest wall that works, 2 × nozzle + clearance (R-FEAT-022 C5) |
| `features/command_params.h` | `param()` and `text_of()`, the two readers of a setting of a feature that the commands of fits, shells, splits, edge profiles and revolve, sweep and loft all use (A-API-1) |
| `eval/model_splits.cpp` | `read_split()` and `place_split()`: the step on the body keeps the half behind the plane, a second step starts a body of its own with the split's ID, the half in front. Both build from the same plane and the same places, so pins and holes fit. Pins Ø4 × 5 mm with a 0.5 mm chamfer; holes larger by the clearance on each side and at the tip; dovetails with 15° sides; bosses with a tap drill or insert hole in the back half and a clearance hole with a seat for the head in the front half, sized from `features/hole_sizes.h` |
| `eval/split_layout.cpp` | Where pins and bosses go: spread as far apart as the cut face allows with 1.2 mm of material round each hole, or at the places given (`places`, `bossPlaces`, from 0 to 1 in the box of the cut face, so they follow the outline when the plane moves). In a hollow body a pin may stand where the face does not close round it. A place without room is named: "Not enough material for pin 1 and pin 2. Move them, use smaller pins or screws, or fewer." |
| `eval/model_lips.cpp` | `read_lip()` and `place_lip()`: the lip on the inner side of the wall of one half, (wall − clearance) ÷ 2 thick and as high as the wall, the groove in the other half with the clearance beside and above it. A lip on a split needs a split on an origin plane. A lip between two bodies (R-FEAT-034) takes each body as it was before the lip; the plane where they meet comes from `seam_of()`, the wall of each is found from the seam into the body (the first section with a closed wall) and the thinner (`thinnest()`) sizes the lip; where a port crosses the seam the lip is cut to the section of the body there, so it stops on both sides; the groove has the clearance on both sides of the lip, as the two walls need not line up (C5). Not meeting on one flat plane is `no_common_plane`, no closed wall along it `no_wall_on_seam` |
| `kernel/splits.h`, `kernel/split.cpp` | `section()`: the loops where a plane cuts a shape, none when it misses ("The plane does not cross this body."); `grown()`: a loop grown or shrunk with sharp corners; `seam_of()`: the flat plane two shapes meet on; `thinnest()`: the thinnest wall of a section; `behind()`: what a plane leaves of a shape on one side, for a [section on a sheet](drawings.md#sections-and-details) |
| `eval/steps.cpp`, `eval/evaluator.cpp` | The entries `split` and `lip`; a step that stands on two bodies is found as `id@body` (`after_id()`). A lip between two bodies makes each wait for the other's earlier state: a body whose step needs another body that is later in the plan is put off and computed after it, and a body that is put off stands in, as it was, for a body made from it (a split half) |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/lip_test.cpp` | A lip between halves split by hand that matches the enclosure (R-FEAT-034 TC-1), walls of 2 and 3 mm with a port (TC-2), bodies apart and solid blocks refused (TC-3) |
| `tests/core/split_test.cpp` | The two-layer toaster split with pins and bosses (R-FEAT-021 TC-1), volumes and the pin fit (TC-2), dovetails (TC-3), a dragged pin, the plane moved and missing, pins without room (TC-4); the night light case, lip, groove, group and undo (R-FEAT-022 TC-1), a wall too thin (TC-2), the split of the group edited to Z 13 (TC-3 without the preview) |
| `tests/shell/viewport_split_test.cpp` | The tool in the window: a block split through the middle with pins, a plane that misses in red with OK off, a two-part enclosure as three steps, the lip tool offering the split, a lip between two bodies clicked in turn; also at 200 % |
| `tests/shell/screens/model_split_body.cpp` | The screen SCR-MODEL-10 and its states `enclosure`, `lip` (on a box hollowed first, as a lip needs) and `lip_bodies` (two hollow halves made by hand) against the mockup ([Screens and mockups](screens.md)) |
| `tests/core/examples/splits.h`, `tests/core/walks/splits.h` | The commands of the module in the examples and the walk of the schema test |
| `tests/naming/names_test.cpp` | The parts `split` and `lip` for lasting names; `gaps.txt` lists their edits not in the corpus |

## Known limits

- One body per split; bodies that share a shell are not offered together (SCR-MODEL-10 E1, R-FEAT-021 C1).
- Pins and bosses cannot be dragged in the view (R-FEAT-021 C8, SCR-MODEL-10 I2); the core takes their places (`places`, `bossPlaces`), the panel does not set them.
- The panel offers one kind of join at a time; the core takes pins and bosses together.
- The ghost shows the back half (for an enclosure the shell), not the upper half lifted (R-FEAT-022 C6, SCR-MODEL-10 S3); the plane is not drawn.
- The history bar shows the three steps of an enclosure one by one; the group is in the features' `group`.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-20 | The page: Split with pins, dovetails and bosses, two-part enclosure, lip (#44) |
| 2 | 2026-12-22 | A lip and groove between two bodies (#137) |
| 3 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area |
