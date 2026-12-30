---
title: Shell and draft
---

# Shell and draft

How the Shell and Draft tools work in the window and in the core, as the code on `main` is built (#41). They implement R-FEAT-013
(hollow a body), R-FEAT-014 (a shell of two layers) and R-FEAT-015 (lean faces for a mould) on the screen SCR-MODEL-07, and are built
like the other model tools of [Extrude, Revolve, Sweep and Loft](model-tools.md) and [Holes and threads](holes.md): a
`ModelOperationMode` with a panel and a live ghost, one command, one step that is rebuilt as [Rebuilding the model](rebuilding.md) says.
Both are own tools of the 3D print type, Shell then Draft (R-TYPE-017 C2), and are in command search.

## From a click to a step

```mermaid
flowchart TD
  start["Shell or Draft<br/><small>toolbar, command search; a selected body or face is taken (I1)</small>"] --> mode["ShellMode<br/><small>a ModelOperationMode for both tools</small>"]
  pick["Click on a face<br/><small>region_pick.h: faceAt(), face_name</small>"] --> mode
  mode --> panel["ShellPanel<br/><small>wall, faces, side, layers, section; or faces, angle, pull</small>"]
  mode --> ghost["PreviewGhost<br/><small>blue; red with the failed face outlined</small>"]
  ghost --> section["SectionView<br/><small>the shell cut through its middle, in the panel</small>"]
  panel -->|"Enter or OK"| cmd["add_shell or add_draft"]
  cmd --> doc["core::Document<br/><small>a step shell-N or draft-N in the part</small>"]
  doc --> worker["eval::Worker<br/><small>model_shells.cpp, kernel shell.cpp and draft.cpp</small>"]
```

Shell: each click on a face of the body leaves it open, a second click closes it again. With a body selected when the tool starts and no
face picked the ghost is a closed hollow. Draft: each click on a face makes it lean; the pull direction is the Top plane until another
plane or a flat face is chosen in the panel ("Face", then a click), and a click on the arrow in the view turns it round. One undo step
per tool run: Enter or OK sends one command; Esc or Cancel sends nothing. A step opened again from the history comes back in the same
panel (`opens()`, `replace_step`).

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `shell_mode.h` | `ShellMode`: the tools `shell` and `draft` in one mode. Keeps the body and the picked faces (`faceName()`, flat only for the pull face), hands the panel's arguments to the ghost, outlines the picked faces in the accent colour and the face the core names when the step fails in red (`PreviewGhost::failedElement()`), and draws the pull direction as an `ExtrudeArrow` labelled "Pull" whose tip a click turns round. Listed once in `buildModes()` (`workspace_modes.cpp`) |
| `shell_panel.h` | `ShellPanel`: for Shell the wall (E1, a value field that takes `=name`), the faces to open (E2), Inside or Outside (E3), the layers with gap, liner and 0 to 12 ribs (E4; two layers are always inside), the section with its sizes as text under it (E5, A1); for Draft the faces (E6), the angle, 2° by default (E7), and the pull direction with a button that turns it (E8). Built on `operation_panel_parts.h` as the other panels are |
| `section_view.h` | `SectionView`: the body before the step without its open faces, and the faces the ghost holds (a preview carries only the faces a step makes), cut through the middle from the front with `render::section()` and drawn in the colour of the text; each layer of the left wall at mid height is labelled "Wall 2 mm", "Gap 1.5 mm", "Liner 1.2 mm" in the project's units. The 3D view is not changed, so nothing has to be put back when the tool ends |
| `preview_ghost.h` | `failedElement()`: the face number from 1 of the place where a red ghost failed, from the preview's `element` |
| `tool_words.cpp`, `pictures_tools.cpp` | The words and the pictures `tool-shell` and `tool-draft` of the two tools |

| File in `src/render/` | What it does |
|---|---|
| `section.h` | `middle_front()`, `section()` (where a plane cuts the triangles of a body, leaving out faces), `join()` and `crossings()` (where the pieces cross a line, each once). No Qt, no graphics device |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/shell_commands.cpp` | The module `shells`: `add_shell`, `edit_shell`, `add_draft`, `edit_draft`, through `add_step()` and `edit_step()` of `shape_commands.h`, with what the settings cannot be (`refused()`) |
| `features/command_params.h` | `param()` and `text_of()`, the two readers of a setting of a feature that the commands of fits, shells, splits, edge profiles and revolve, sweep and loft all use (A-API-1) |
| `eval/model_shells.cpp` | `read_shell()` and `read_draft()` take the body and the picks; `shell()` and `draft()` build the step; `through_layers()` gives the depth of the extent "Through all layers" of a cut (R-FEAT-014 C4, read in `model_reads.cpp`) |
| `eval/steps.cpp` | The entries `shell` (sizes `wall`, `gap`, `liner`, number `ribs`) and `draft` (number `angle`), version 1, placed onto the body |
| `kernel/shells.h`, `kernel/shell.cpp` | `hollow()`: one layer inwards or outwards, or two layers with ribs as thick as the liner, evenly spaced along the longest side in the gap under the face opposite the opening (the top of a closed body). Without ribs the body holds two solids, wall and liner. A wall that does not fit fails with `wall_too_thick`, the face of the thinnest place and the largest wall that builds, rounded down to 0.1 mm, found with at most 8 tries within 2 s (R-HIST-010); layers that do not fit fail with `layers_do_not_fit` and their sum |
| `kernel/shell_work.h` | The kernel headers and the names (`Error`, `Failure`, `From`, `Made`, `Result`, in `kernel::work`) that `shell.cpp` and `draft.cpp` both use |
| `kernel/draft.cpp` | `lean()`: turns each face about its line in the neutral plane so that the body gets smaller in the pull direction, keeps the face numbers, and names each face that cannot lean |
| `hc_preview.cpp` | A failed preview carries `element`, the face the step names, so that the ghost can mark it |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/shell_test.cpp` | The storage bin, closed and outside shells, a wall too thick with a wall that fits (R-FEAT-013 TC-1 to TC-3), the toaster of two layers with and without ribs, the slot through all layers, no room for the layers (R-FEAT-014 TC-1 to TC-3), settings that are refused |
| `tests/core/draft_test.cpp` | A block leaned and turned round, names kept, a face that cannot lean named (R-FEAT-015 TC-1, TC-2), angles out of range |
| `tests/render/section_test.cpp` | The section of a block and of a hollow, faces left out, two sections joined, crossings counted once |
| `tests/shell/viewport_shell_test.cpp` | The tools in the window: the top of a block left open with the section "Wall 2 mm", a wall too thick in red with a size to try (R-FEAT-013 TC-4), two layers with their sizes, a draft whose arrow is turned round; also at 200 % |
| `tests/shell/screens/model_shell.cpp` | The screen SCR-MODEL-07, and its state `draft`, against the mockup ([Screens and mockups](screens.md)) |

## Known limits

- Without ribs the two layers are two solids in one body, not two bodies named Outer and Liner (R-FEAT-014 C3).
- The extent "Through all layers" is in the core (`extent: "layers"`) but not yet in the Extrude panel.
- The neutral plane of a draft is the plane of the pull direction; the core takes another (`neutral`), the panel does not offer it yet.
- The corpus of models for names (R-HIST-007) has no shell or draft yet: `tests/naming/gaps.txt` lists their six edits, and `names_test` gives each a small part.
- The section is drawn in the panel, not as a cut through the 3D view as the mockup shows it.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-20 | The page: Shell and Draft, the section in the panel, the red outline of a failed place (#41) |
| 2 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area |
