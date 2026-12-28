---
title: Holes and threads
---

# Holes and threads

How the Hole tool works in the window and in the core, as the code on `main` is built (#42). It implements R-FEAT-016 (holes from a library
of sizes) and R-FEAT-017 (threads shown or modelled) on the screen SCR-MODEL-08, and is built like the other model tools of
[Extrude, Revolve, Sweep and Loft](model-tools.md): a `ModelOperationMode` with a panel and a live ghost, one `add_hole` command, one step
that is rebuilt as [Rebuilding the model](rebuilding.md) says.

## From a click to a step

```mermaid
flowchart TD
  pick["Click on a flat face of a body<br/><small>region_pick.h: faceAt()</small>"] --> view["hole_place view<br/><small>the face's name, X and Y in its frame</small>"]
  view --> mode["HoleMode<br/><small>a ModelOperationMode</small>"]
  mode --> panel["HolePanel<br/><small>type, size, depth, positions, thread</small>"]
  mode --> ghost["PreviewGhost<br/><small>blue; red when it cannot be built; amber with a check</small>"]
  panel -->|"Enter or OK"| cmd["add_hole"]
  cmd --> doc["core::Document<br/><small>a step hole-N in the part</small>"]
  doc --> worker["eval::Worker<br/><small>model_holes.cpp, kernel</small>"]
```

A click on a flat face puts a hole there; more clicks on the same face add more holes to the same step, a click on another face starts
again on it. The positions are in the panel as X and Y in millimetres and can be typed. One undo step per tool run: Enter or OK sends one
`add_hole` and selects the new step; Esc or Cancel sends nothing.

## The holes of a router base (R-LIB-016 C2)

In a project whose shelves include Router bases, the panel has the row Pattern (E8): None, the listed bases, and the plates that members
have measured. With a pattern chosen, the size becomes the clearance of the base's screw (or the measured hole), and one click puts all its
holes on the face at once:

- on a **round edge**, such as the bit opening, they lie around its centre. The step keeps the edge, so the holes move with the opening. The
  view `hole_place` takes the `edge` and answers with its centre and the flat face beside it; an edge under the pointer is taken before the face;
- on a **point** of the face, they lie around that point.

The numbers come from the entry when the pattern is chosen; the step holds them, and a library entry that changes later changes no
project. A pattern cannot be turned, and on a face seen from below it is mirrored. Without a pattern, clicks do what they did before.

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `hole_mode.h` | `HoleMode`: the tool `hole` (key H). Asks the core where a click lies on the face (`hole_place`), keeps the face and the positions, hands the panel's arguments to the ghost through `preview()`, and says in the hint what does not go together. Listed once in `buildModes()` (`workspace_modes.cpp`) |
| `hole_panel.h` | `HolePanel`: the type as six picture buttons in two columns (E1, pictures `hole-*` in `pictures.cpp`), the size from the library (E2, read from the view `hole_sizes`), the diameter and the head rows the type has (E3), Through or Depth, and the length of an insert (E4), the positions with a cross to take one out (E5), the thread as Shown only or Modelled (E6) and the angle of a slot (E7). It builds on `operation_panel_parts.h` as the other panels do; the size of its pictures follows the interface scale (`whenScaled`) |
| `preview_ghost.h` | Besides the blue ghost and the red one, `check()`: a step that is built but worth a look (a thread finer than the printer can make) is drawn in amber (`theme.h`: `ghostCheck`) with its words under the fields, and can still be added |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/hole_sizes.h` | The library: metric screws, the unified inch screws and heat-set inserts, each with clearance, head, head depth, countersunk head and angle, tap drill and where the numbers come from (A-LIB-1). A step stores the ID of its size, never the numbers |
| `features/hole.h` | What a hole is: its kinds, its form for a size (`form_of()`), the drill tip of a drilled hole, the depth of a countersink, what does not go together (`refused()`), the frame of a face (X level, from the project's origin as seen on the face) and the room under a position (`room_at()`, so a hole that runs out of the part is found) |
| `features/hole_commands.cpp` | The module `holes`: `add_hole`, `edit_hole`, and the views `hole_sizes`, `threads` (the threads of a part, for the texture drawing still to come) and `hole_place`. Adding and changing a step whose sizes may be formulas is shared with Revolve, Sweep and Loft: `add_step()` and `edit_step()` of `shape_commands.h` |
| `eval/model_holes.cpp` | `read_hole()` takes the face, its body and the printer's nozzle; `hole()` cuts each hole from the body, with its thread when it is modelled, and marks the step with "This thread may not print: use a heat-set insert." when the pitch is less than twice the nozzle (R-FEAT-017 C5) |
| `eval/steps.cpp` | The entry `hole`, version 1, sizes `diameter`, `head`, `headDepth`, `depth`, `length`, placed onto the body of its face |
| `kernel/thread.h` | `thread_cutter()`: the ISO 68-1 thread as a solid to cut, in a hole or on a shaft, with half the printer's clearance on each flank, pitch 0.4 to 4 mm and at most 20 turns; `crossings()`, where a line enters and leaves a solid |
| `eval/preview.h`, `hc_preview.cpp` | A preview carries the `check` of its step, so the ghost can show it |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/hole_test.cpp` | The library, the forms, the commands and what they refuse, the steps cut into a block (R-FEAT-016 TC-1 to TC-4, TC-7; R-FEAT-017 TC-1, TC-3) |
| `tests/core/thread_test.cpp` | The thread cutter in a hole and on a shaft, its limits (R-FEAT-017 TC-2) |
| `tests/shell/viewport_hole_test.cpp` | The tool in the window: an M4 counterbore by its size (R-FEAT-016 TC-5), a tapped hole that is too fine is amber and can still be added (TC-6), Esc leaves the project as it was; also at 200 %; the pattern of a base around an opening and around a point (R-LIB-016 TC-1, TC-2) |
| `tests/shell/screens/model_hole.cpp` | The screen SCR-MODEL-08 against its mockup ([Screens and mockups](screens.md)) |

## Known limits

- Holes are placed by clicking on a flat face and typing X and Y; sketch points and "Centred on" an edge are not in the panel yet (the
  core takes an edge). A slot's direction is an angle, not a line or an edge.
- The panel offers the patterns of router bases only; [Pattern](patterns.md) can repeat the step through the command.
- A thread on a round shaft is in the kernel but not a step yet; the texture of a shown thread is not drawn yet (the view `threads` gives
  its data).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-18 | The page: the Hole tool, its library, the thread cutter and the amber ghost (#42) |
| 2 | 2026-12-27 | Pattern exists (audit, #371) |
| 3 | 2026-12-28 | The holes of a router base, around an opening or a point (#83) |
