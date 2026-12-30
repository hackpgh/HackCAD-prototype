---
title: Edge profile
---

# Edge profile

How the tool Edge profile works in the window and in the core, as the code on `main` is built (#47). It implements R-FEAT-026
(run a closed profile round picked edges as a cut, a join or a new body) on the screen SCR-MODEL-12. The step keeps a reference to
the profile's sketch and the lasting names of the edges, never the swept shape, so a cell, its foot and the stacking lip made from
one sketch change together.

## From a click to a step

```mermaid
flowchart TD
  tool["Edge profile<br/><small>Model toolbar of 3D print, command search: lip, groove, router, roundover, ogee</small>"] --> mode["EdgeProfileMode<br/><small>a ModelOperationMode</small>"]
  click["Click on an edge<br/><small>its tangent chain, or out again</small>"] --> mode
  mode --> panel["EdgeProfilePanel<br/><small>Profile, Edges, Operation, Fit, Turn, Inset</small>"]
  mode -->|"preview"| ghost["PreviewGhost<br/><small>red with the corner on a failure</small>"]
  panel -->|"OK or Enter"| add["add_edge_profile"]
  add --> doc["core::Document"]
  doc --> worker["eval::Worker<br/><small>model_edge_profiles.cpp</small>"]
  worker --> kernel["kernel::along_edges<br/><small>edge_profile.cpp</small>"]
```

The tool takes the edges selected when it starts as its first picks. While it is on, a click on an edge of a body picks that edge
and the edges that go on from it smoothly (the `edge_pick` view with `chain`); a click on a picked edge takes its chain out, and
the cross in the Edges row takes all of them away. A click on another body starts again on that body. The Profile drop-down lists
the sketches of the part, newest first, and is read again when the features change, so a sketch drawn meanwhile appears. The ghost
comes as soon as there is a sketch and an edge and grows with each further edge. The status bar says "Pick a profile sketch, or
sketch a new one" while there is no sketch, then "Click the edges to run the profile along".

## How the profile lies

The profile is read in the sketch's own X and Y, whatever plane the sketch lies on. `kernel::edge_frames()` puts its origin on the
start of each chain of edges, with X into the face the edge bounds (the face most edges of the chain bound, else the one that faces
up most) and Y up along the other face. Upside down turns Y round, Other side turns X round, and the inset moves the origin along X.
A fit grows every outline of the profile by its gap (R-FEAT-023's `gap_of()`) for a cut, and shrinks it for a join or a new body.

`kernel::along_edges()` sweeps the profile along the spine of each chain with `BRepOffsetAPI_MakePipeShell` and right-corner
transitions, so sharp corners are mitred and arcs are followed with the profile turned round their axis. Before sweeping it samples
the profile and refuses a chain where a curved edge's axis is within the profile's reach: `corner_too_tight`, with that edge in
`Failure::part`, so the evaluator names it ("Profile too wide for this corner: Edge between Top face and Side 11. The profile
reaches 5 mm towards the axis of a corner of 2 mm.") and the ghost draws it red. An open profile is refused with "This profile is
open: close it or use Sweep." before anything is swept.

When the picked edges belong to another body that later steps change, as the cell cut after its own foot, the edges are read as that
body was at this step (`model_steps::last_before()`, in `model_reads.cpp`), so the foot does not move when the cell is cut.

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `edge_profile_mode.h` | `EdgeProfileMode`: the tool `edge_profile`. Picks tangent chains, keeps the body, lists the part's sketches, draws the picked edges in the accent colour and the failing corner red, sends `add_edge_profile`; opening a step again sends `edit_edge_profile`. Listed once in `buildModes()` (`workspace_modes.cpp`) |
| `edge_profile_panel.h` | `EdgeProfilePanel`: Profile (E1), the number of edges with a cross (E2), Cut, Join and New body as three toggle buttons, Cut first (E3), Fit with each fit's feel (E4), Upside down and Other side in the row Turn (E5), Inset as a value field that takes `=name` (E6), then the red and amber lines and OK and Cancel |
| `tool_words.cpp`, `pictures_tools.cpp` | The words and the picture of `edge_profile`; `data/tool_sets.json` and `data/profiles/print3d.json` put it on the toolbar after Fit |

## In the core

| File in `src/core/` | What it does |
|---|---|
| `kernel/edge_profiles.h`, `kernel/edge_profile.cpp` | `EdgeRun`, `edge_frames()` and `along_edges()`: chains of the picked edges, the frame at the start of each, the corner check and the sweep, with the sides named from the pieces of the profile as an extrude names them |
| `eval/model_edge_profiles.cpp` | `read_edge_profile()` reads the sketch, the edges by their lasting names, the operation, the fit and the turns; `edge_profile()` builds the step and joins, cuts or keeps the result as its own body |
| `features/edge_profile_commands.cpp` | The module `edge_profiles`: `add_edge_profile` and `edit_edge_profile`; IDs `edge_profile-1`, `edge_profile-2` and so on |
| `features/command_params.h` | `param()` and `text_of()`, the two readers of a setting of a feature that the commands of fits, shells, splits, edge profiles and revolve, sweep and loft all use (A-API-1) |
| `kernel/kernel.h`, `eval/evaluator.cpp` | The error `corner_too_tight` and its advice: "Make the profile narrower, round the corner more, or move the profile with Inset." |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/edge_profile_test.cpp` | The Gridfinity cell with equal sections and 45° in the corners (R-FEAT-026 TC-1); the matching foot with Clearance, before and after the sketch changes (TC-2); the lip joined upside down, mitred sharp corners, an open profile and a corner too tight (TC-3); the inset and Other side; a new body round the loop |
| `tests/shell/viewport_edge_profile_test.cpp` | The tool in the window: two edges picked, taken out and picked again, the turns and the fit, OK; an open profile red with Cancel; a profile too wide for a post, red with the edge; also at 200 % |
| `tests/shell/screens/model_edge_profile.cpp` | The screen SCR-MODEL-12 ([Screens and mockups](screens.md)) |
| `tests/core/examples/edge_profiles.h`, `tests/core/walks/edge_profiles.h` | The commands of the module in the examples and the walk of the schema test |
| `tests/naming/names_test.cpp` | The part `edge_profile` for lasting names; `gaps.txt` lists its edits not in the corpus |

## Known limits

- No pictures of recent profiles and no "Sketch a new one" in the panel (SCR-MODEL-12 E1 as designed first): a profile is drawn with the Sketch tool, on any plane, before the tool is used.
- The Woodworking toolbar does not have the tool, and there are no router bits on the Hardware shelf; the tool is on the toolbar of 3D print and in the command search.
- Edges that branch (three picked edges at one corner) are refused; pick the loops one by one.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-20 | The page: Edge profile (#47) |
| 2 | 2026-12-30 | What the Woodworking toolbar lacks (audit, #402) |
| 3 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area |
