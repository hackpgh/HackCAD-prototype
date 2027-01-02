---
title: Extrude, Revolve, Sweep and Loft
---

# Extrude, Revolve, Sweep and Loft

How the four tools that make a body from sketches work in the window and in the core, as the code on `main` is built (#29 for Extrude and
Push-pull, #30 for Revolve, Sweep and Loft). It realizes the shell part of A-UI-1 and the commands of A-DOC-1 for these steps, and implements
R-FEAT-004 (the offer to take the matching regions too), R-FEAT-005 (Revolve), R-FEAT-006 (Sweep, also along a curved face) and R-FEAT-007 (Loft)
on the screens SCR-MODEL-05 (Extrude, Push-pull) and SCR-MODEL-13 (Revolve, Sweep, Loft). The live ghost of all four tools, the arrow of Extrude and the
operation that follows the side of a drag are from #31 (R-FEAT-008, R-FEAT-009). The solid itself comes from the
[kernel adapter](kernel.md); the step is rebuilt as [Rebuilding the model](rebuilding.md) says.

## From a click to a step

```mermaid
flowchart TD
  pick["Click in the 3D view<br/><small>region_pick.h: a region, a curve, a face</small>"] --> mode["ExtrudeMode or ShapeMode<br/><small>a ModelOperationMode: a WorkspaceMode and a ViewLayer</small>"]
  mode --> panel["ExtrudePanel or ShapePanel<br/><small>fields in the properties</small>"]
  mode --> ghost["The ghost<br/><small>preview_ghost.h: a preview of the core; shape_ghost.h: lines</small>"]
  mode --> arrow["The arrow<br/><small>extrude_arrow.h: drag to set the distance</small>"]
  panel -->|"Enter or OK: arguments()"| cmd["add_extrude, add_push_pull,<br/>add_revolve, add_sweep, add_loft"]
  cmd --> doc["core::Document<br/><small>one step in the part, at the history bar</small>"]
  doc --> worker["eval::Worker<br/><small>model_shapes.cpp, kernel</small>"]
  worker -->|"rebuilt, or the reason it failed"| mode
```

One undo step per tool run: Enter or OK sends one `add_*` command and selects the new step; Esc or Cancel sends nothing. A step that the core
takes but the kernel cannot build is taken back once the rebuild has said so, and its reason (with the advice of the error) stands in the
panel (S3 of SCR-MODEL-05, S3 of SCR-MODEL-13); the project is as it was.

## In the shell

| File in `src/shell/` | What it does |
|---|---|
| `model_operation_mode.h` | `ModelOperationMode`, the base of both modes (#234): it turns the tool on and off (`begin()` and `forget()` are the mode's own), puts the panel into the properties, opens it over a narrow window once something is picked and closes only what it opened (`openOver()`), sends the command (`add()`), finds the new step and waits for its rebuild; a step that cannot be built is undone and its reason goes to the panel (`notBuilt()`), one that could is said to screen readers (`saying()`), ends the tool and is selected. The tool stays open until then, since a step that fails must find its settings again; after 300 ms the panel says "Building the step…". `openOver()` also puts the keyboard in the first field once something is picked, unless it is in another field or window (`keysAreFree()`). It answers the properties, a new project and leaving the workspace. What a mode picks in the view, its panel and its arguments stay in the mode. A new model tool that adds one step from a panel derives from it. What the picking tools (Fit, Hole, Shell, Split, Edge profile, Fillet and Chamfer, Pattern) would otherwise each write again is here (#295, A-UI-1): `present()` ends a mode's `show()` (open the properties, focus the panel, renew the ghost, announce, repaint), `drawGhostOn()` and `drawOutlines()` draw the ghost and the picked outlines with the failed one in red, `lacks()` words what `command()` is missing, `clickBody()` is the click of a tool that works on whole bodies (Fit, Joint, Drawers), which takes the one hit in its `useBody()`, and the macros `MODEL_OPERATION_PUBLIC_OVERRIDES` and `MODEL_OPERATION_STEP_OVERRIDES` declare the overrides a tool has to give |
| `edge_pick.h` | The edge tools' shared part (#295): `edge_pick::edgeAt()` finds the edge under a click, `takeClick()` takes the click while the tool is on (faces are not picked), and `ask()` asks the core for edges (`edge_pick`, `inside_edges`) and gives the reason when it has none. `EdgesMode` and `EdgeProfileMode` use it |
| `panel_status.h` | `PanelStatus` (#295): the foot every step panel has, as a base class beside `ToolPanel`: `refuse()` and `problem()` for the red line, `warn()` and `warning()` for the amber one, `setAcceptable()` and `isAcceptable()` for OK. The panel calls `attachStatus()` once its rows and its OK exist; Fit, Hole, Shell, Split, Edge profile, Pattern and Fillet use it |
| `widget_forwards.h` | Declarations of the Qt classes that the headers of panels and dialogs name (#406). The headers of the cut, job, joint, assembly joint, print feature and breadboard fields and of the cutting and plan set dialogs include it instead of keeping their own lists. The panels of the belt drive, of a stock, of Fillet and Chamfer and of Position include it too (#463) |
| `extrude_mode.h` | `ExtrudeMode`: the tool `extrude`, called Push-pull while only flat faces are selected (`ToolWords::onFlatFaces`). Picks closed regions of sketches, or faces of one body; sends `add_extrude` for regions and `add_push_pull` for faces. Started with a finished sketch selected, it takes that sketch's material regions at once (`pickSelectedSketch()`, #249, R-FEAT-002 C10) |
| `extrude_panel.h` | `ExtrudePanel`: what is picked (E1), the distance and "To face" (E2), the direction (E3), where it starts (E4), the taper (E5), the operation (E6), OK and Cancel (E10). It changes nothing in the project; `arguments()` is what the mode sends |
| `matching_card.h` | `MatchingCard`, a `FloatingCard`: "Select the matching one too?" with Yes and No, beside the pointer, once for each region that has others of its shape in its sketch (R-FEAT-004 C2). It closes when another region is picked, the view is dragged or somebody types (C3) |
| `shape_mode.h` | `ShapeMode`: one class for the three tools `revolve`, `sweep` and `loft`, told which by its `Kind`. Revolve takes closed regions of one sketch and a line of it as the axis, which it takes by itself when the sketch has one construction line (R-FEAT-005 TC-4), or an axis of `revolve_axes.h`: while Revolve is open it draws them in the colours of the axes, and once regions are picked lights the one under the pointer (`lit()` is `axis:<name>`) and takes it on a click; one out of the profile's plane is refused with the reason in the hint bar (`pickAxis()`), as is a click on nothing (#254, R-FEAT-005 TC-5). Sweep takes a closed region, or a circle of the diameter in the panel, and connected curves of a sketch as its path. Loft takes two or more regions in the order of the panel's list |
| `revolve_axes.h` | The axes Revolve offers (#254): the X, Y and Z lines of the origin, as long as the origin planes are wide (`render::origin_plane_half()`) or farther when a sketch reaches farther, and the sketch's own x and y through its origin unless they lie on an origin line (`revolveAxes()`); the one near the pointer and not hidden by the model (`axisAt()`, by `isHiddenAt()` of `region_pick.h`); an axis in the sketch's coordinates, or none when it is out of its plane (`axisInSketch()`); and the words for them in the panel (`axisWords()`: X, Y, Z, Sketch x, Sketch y) |
| `shape_panel.h` | `ShapePanel`: the profile (E1) as a list in loft order, the axis (E2) and the angle (E3) of a revolve, the path (E4), following it or upright (E5), a round profile (E7), the operation (E9), OK and Cancel. It is a panel of one of three kinds, and names its parts for the screen check only while it is shown |
| `operation_panel_parts.h` | What the two panels share (#233): the panel and form layouts, a row of a field and what stands beside it (`rowOf`), the clear cross (`crossOf`), a row named by its clause (`addNamedRow`, and `addPart`, which also keeps it among the parts the panel names; Hole, Pattern and Fillet use it too, #248), the operation list (New body, Join, Cut, Intersect: `fillOperations`), the fields in a scroll area above OK and Cancel (`addScrolled`, `addOkCancel`, which names the buttons `<prefix>Ok` and `<prefix>Cancel`), the problem row in the colour of what is wrong (`showProblem`) and Enter outside an open list (`isEnter`). A new panel of a model tool builds on it rather than copying a panel |
| `tool_panel.h` | `ToolPanel`, the base of `ExtrudePanel`, `ShapePanel`, `HolePanel` and `PatternPanel` (#248): the signals each panel gives whoever has it, the clear cross (`clearWanted`), OK or Enter (`accepted`), Cancel (`cancelled`) and any change (`edited`). The panel's own signals stay in it, such as `clearPathWanted` of a sweep |
| `preview_ghost.h` | `PreviewGhost` (#31): whenever a field changes, `ModelOperationMode::preview()` hands it the command the tool would send (`command()`), and it asks the core for a preview (`hc_request_preview`, R-FEAT-008). The newest ghost that is ready is drawn as translucent blue faces with dashed edges (`theme.h`: `ghost`), the material a cut takes away the same way; a step that cannot be built keeps the last shape, turns red (`ghostFailed`) and gives its reason to the problem row, and Enter does nothing then (S3). The last ghost stays until the next is ready (S4). It is a child of the mode and is cleared when the tool ends |
| `extrude_arrow.h` | `ExtrudeArrow`: the small arrow at the middle of the picked regions, along their normal, with the distance beside its tip (E8). It is drawn only for regions, not for faces, and cannot be grabbed when it is seen end on, so a click there picks what lies under it. `ExtrudeMode` drags it in steps that follow the zoom (`dragStep()`), keeps where on the arrow it was grabbed, writes the distance into the field (I3), and on a face sketch turns Join into Cut when the drag, or a typed distance (`distanceTyped()`), goes into the body and back when it comes out, unless the operation was chosen in the list (E6) |
| `shape_ghost.h` | The thin lines of the ghost of a revolve (the profile at its start, end and every 90° between, and the paths of some points) and of a loft, and what they tell before the step is added: whether a profile lies across its axis (S2, shown red) and whether a loft folds back on itself. It knows nothing of windows |
| `region_pick.h` | What the four modes share: the region of a sketch under the pointer (the smallest where sketches lie over each other), the face of the model in front of it, the curve of a sketch near it, and the construction lines. `materialRegions()` gives the regions of a sketch that are material by the even-odd rule: a plate with its holes, without the discs of the holes |

The hint bar asks for what is still missing (S1), in the words of `ShapeMode::missing()`, and ends "Enter adds the step · Esc cancels". Each panel
opens over the view when the window is narrow, as [Window and projects](window.md#to-build-a-tool) describes. Both modes are listed once in
`buildModes()`.

## In the core

| File in `src/core/` | What it does |
|---|---|
| `features/extrude_commands.cpp` | `add_extrude`, `edit_extrude`, `add_push_pull`, `edit_push_pull`; the module `extrude`, with the views `face_name` and `matching_regions` (`extrude_views.cpp`, which read the face with `attach::clicked_face()` and the sketch with `sketch_args::find_sketch()`). Its helpers, shared with `shape_commands.cpp` and the commands of `attach/`, are in `command_support.h` |
| `features/shape_commands.cpp` | The module `shapes`: `add_revolve`, `edit_revolve`, `add_sweep`, `edit_sweep`, `add_loft`, `edit_loft`. Each adds a feature `revolve-N`, `sweep-N` or `loft-N` at the history bar, takes its settings as formulas where they are lengths, and refuses a revolve without a sketch and regions, a sweep with both or neither of a profile and a `diameter`, or without a path, and a loft of fewer than two profiles. A sweep that follows a face (`followFace`) says it needs the bodies |
| `eval/steps.cpp` | The three entries in `registry()`, each at version 1: `revolve` and `loft` state no sizes, `sweep` states `diameter`; all three are placed like an extrude (`place_extrude`) |
| `eval/model_shape_reads.cpp` | `read_revolve`, `read_sweep` and `read_loft`: what `plan_of()` takes from the feature and the model besides the sizes: the planes of the sketches, the curves of a path or guide as Bézier pieces, the face a sweep follows (with its body in `uses`), the operation and its body; the axis of a revolve as two points of its sketch, or as a point and direction in space for `origin-x`, `origin-y` and `origin-z` (#254), which `model_shapes.cpp` turns with the kernel, refusing one out of the profile's plane. It evaluates no shape. The readers it shares with Extrude are in `eval/model_reads.cpp`, declared in `model_steps.h`: `numbers()` (a list of numbers in JSON), `drawing_of()` (the sketch a feature names, or why not), `take_plane_as()` (where a sketch lies, under a prefix), `take_drawing_regions()` (the sketch, its regions and its plane, for Revolve and a Sweep with a profile) and `take_body()` (the body of Join, Cut and Intersect: as named, else the one the sketch lies on, else the last) |
| `eval/model_shapes.cpp` | `revolve`, `sweep` and `loft`: the kernel call for each, each region made on its own, named and joined, then joined, cut or intersected onto the body of the operation |
| `kernel/revolve.cpp`, `sweep.cpp`, `loft.cpp`, `path.cpp`, `follow.cpp` | The solids ([Kernel adapter](kernel.md#revolve-sweep-and-loft)) |

The settings of a step are in the project file as for any step ([Project files and recovery](files.md)); `angle` (degrees, 360 for a full turn),
`upright` (a sweep kept upright instead of following its path), `diameter`, `operation` and, for Extrude, `distance`, `offset`, `taper`,
`direction`, `reverse` and `toFace` are the arguments of the commands. A length of the list may be a formula ([Parameters and formulas](parameters.md)).

## Tests

| Test | What it holds |
|---|---|
| `tests/core/extrude_test.cpp`, `push_pull_test.cpp` | Extrude and Push-pull as functions |
| `tests/core/revolve_test.cpp`, `sweep_test.cpp`, `loft_test.cpp` | The kernel operations and their errors; the follow of a face round a corner takes about 1 s, the loft with a guide 0.3 s, the others 0.02 to 0.07 s |
| `tests/core/shapes_test.cpp` | The six commands: what they add, what they refuse, a revolve that joins a body |
| `tests/shell/viewport_extrude_test.cpp` | The panel and the mode of SCR-MODEL-05: two regions with a formula, matching slots cut in one step, typing answers no, a negative distance on One side is stored as the length with `reverse` (R-FEAT-002 C9), a step that cannot be built is taken back, Esc leaves the project as it was |
| `tests/shell/viewport_ghost_test.cpp` | R-FEAT-009: a dragged and a typed distance agree (TC-1), a drag into the body cuts and out of it joins, a Cut chosen in the list stays (TC-2), a cut that takes nothing is red, Enter does nothing and Esc leaves the project as it was (TC-3, with Extrude instead of a fillet), each of the four tools shows a ghost within 1 s (TC-4); also at 200 % |
| `tests/core/preview_test.cpp`, `tests/benchmarks/preview_benchmark_test.cpp` | R-FEAT-008: previews in the core ([Rebuilding the model](rebuilding.md#previews)) |
| `tests/shell/viewport_shape_test.cpp` | SCR-MODEL-13: one construction line is the axis, a profile across the axis is red, a revolve is added, a pipe along two lines, the profiles of a loft are reordered |
| `tests/shell/screens/model_extrude.cpp`, `model_shapes.cpp` | The screens of SCR-MODEL-05 and SCR-MODEL-13 against their mockups ([Screens and mockups](screens.md)) |

## Known limits

- Revolve, Sweep and Loft take no edge of a body as an axis or a path, and a followed face must start flat ([Kernel adapter](kernel.md#known-limits)).
- Their toolbar buttons crowd the Model toolbar in a narrow window, where the extra tools go under "More".
- A sweep along a curved face is the slow one of the four.
- Only Extrude of regions has an arrow; Push-pull of faces, Revolve, Sweep and Loft are set in their panels, with a ghost. The socket where a
  picked region joins a body (SCR-MODEL-05 E7) is not built.
- A ghost shows the faces a step makes and those it takes away whole; a face that is only cut smaller is shown by its new part.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-18 | The page, from the audit of #232, written from the code at `main` |
| 2 | 2026-12-18 | `operation_panel_parts.h`: the parts `ExtrudePanel` and `ShapePanel` share, moved into one unit; nothing visible changed (#233) |
| 3 | 2026-12-18 | `model_operation_mode.h`: what `ExtrudeMode` and `ShapeMode` share, moved into one base; nothing visible changed (#234). The hint of a shape tool comes from `missing()` |
| 4 | 2026-12-18 | The step readers that `model_reads.cpp` and `model_shape_reads.cpp` repeated (`numbers()`, `drawing_of()`, `take_plane_as()`, the sketch with its regions and plane, the body of the operation) are in `model_reads.cpp` once, declared in `model_steps.h`; nothing changed in what a step takes (#236) |
| 5 | 2026-12-18 | The helpers `extrude_commands.cpp` and `shape_commands.cpp` repeated (the names they use, the type of a step, whether a setting names a sketch, the part of a feature, the refusal of an edit of another type) are in `command_support.h`; the views `face_name` and `matching_regions` share `clicked_face()` and `find_sketch()` with `sketch` and `sketch_face`; nothing a command or view answers changed (#235) |
| 6 | 2026-12-18 | The live ghost (`preview_ghost.h`), the arrow of Extrude (`extrude_arrow.h`), the operation that follows the side of a drag, and `viewport_ghost_test` (#31) |
| 7 | 2026-12-18 | `tool_panel.h`: the signals of the four panels in one base; `addPart()` in `operation_panel_parts.h`; nothing visible changed (#248) |
| 8 | 2026-12-18 | Extrude takes a selected finished sketch at once (`pickSelectedSketch()`, `materialRegions()`); a selected sketch is the use `Sketch` of the tool register (#249) |
| 9 | 2026-12-18 | Revolve takes the X, Y or Z line of the origin and the sketch's own x and y as its axis (`revolve_axes.h`); the core reads `origin-x`, `origin-y` and `origin-z` as an axis in space (#254) |
| 10 | 2026-12-20 | The helpers the step modules repeated are in `model_steps.cpp`, declared in `model_steps.h`: `moved_by()` (lips, splits, fits), `dot()`, `times()`, `plus()` and `minus()` (mirrors, patterns), `join_into()` (the join of each region's chain into the running shape, with the face names followed: edge profiles, shapes) and `default_gap()` (a fit's gap into a step: edge profiles, fits); `show_mm()` in `core/units.h` is the length of a lip message; nothing a step computes changed (#293) |
| 11 | 2026-12-27 | `clickBody()` and `useBody()` are in `ModelOperationMode`, so that Fit uses them too (refactor, #374) |
| 12 | 2026-12-30 | `widget_forwards.h`: one header of Qt class declarations for panel and dialog headers; nothing visible changed (refactor, #406) |
| 13 | 2026-12-30 | A typed sign chooses Join or Cut; the first field takes the keyboard in every window; "Building the step…" while a step is built (#424) |
| 14 | 2027-01-02 | `widget_forwards.h` in four more panel headers; nothing visible changed (refactor, #463) |
