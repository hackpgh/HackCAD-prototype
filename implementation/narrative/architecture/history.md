---
title: The history of a part
---

# The history of a part

How the steps of a part are listed, rolled back, switched off, moved and deleted, and how each is pictured and compared, as the code on `main` is
built (#32 to #35). It realizes R-HIST-008, R-HIST-009, R-HIST-011, R-HIST-012, R-HIST-016, R-HIST-017 and parts of R-HIST-006 and R-HIST-010 on the screens SCR-MODEL-02 (the
history bar), SCR-MODEL-03 (Split view) and DLG-MODEL-01 (Suppress in the card); what is not met is listed at the end.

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
| `history` | none | The parts, each with its `marker` and its steps: `id`, `type`, `name`, `suppressed`, `condition` (`parameter`, `value`, `text`, `off` while it is off; [Conditions on features](conditions.md)), `free` (a sketch that is not fully defined, and the first step built on it), its key value (`field`, `mm`, `formula`), and `needs`: the steps it needs and what it takes from each, in words |
| `history_move` | as `move_steps` | Whether `move_steps` would take the move, and why not; the timeline asks it while a step is dragged |
| `step_shapes` | `part` | The shape after each step, also after the bar; [below](#pictures-of-the-steps-and-split-view). Read apart |

What a step needs (`needs_of()`) is read from its settings, not from a built shape: a sketch or plane by its ID, a face or edge by the step whose name it
carries, a body by the steps that made it. So the list is the same in any order of the steps and while some are not built, and the refusal of a move does
not wait for a rebuild. It reads them from the plan of the model (`steps_of()`), which the view `history` makes once and hands to `needs_of()` for every part (#372). With 300 parts of one extrude each, the view took about 35 ms before that and 0.55 ms
after (optimized build, Apple M5 Pro), and renaming a step in the window about 120 ms before and 60 ms after. `every_swap_agrees_with_the_needs` (`tests/core/history_test.cpp`) swaps every pair of steps once and compares the answer with
the list.

## The timeline in the window

`src/shell/timeline.h/.cpp` is the history bar (SCR-SHELL-02.E11, SCR-MODEL-02; `timeline_history.cpp` reads the view `history` into `HistoryPart` and `HistoryStep`, with each step's condition and whether it is off); it was part of `model_tree.cpp` before #32. `timeline_input.cpp` (#356) holds what the pointer and the keys do on a step and the bar: `eventFilter()`, `key()`, and the dragging, `land()` for the insertion mark under the pointer, `drop()` and `stopDragging()`. On
every change of the project it takes the history from `Project::history()` and shows the steps of one part: the one chosen in the tree, or the part of what was selected, and else the part where the
work goes on (a new part, or one that got a new step).

`Project::history()` reads and parses the view once for each change of the document and keeps it: the timeline, the banner of a step that is open
again and the Used by strip (which asks only while a sketch is open) share it. `Project::readDocument()` drops it before the first signal of a change,
so whoever hears one reads the new history; `historyReads()` counts the reads for `theViewIsReadOnceForEachChange` (`tests/shell/timeline_test.cpp`).
The panel of a step that is opened again still reads that step's condition from the view by itself.

| On the bar | What happens |
|---|---|
| Double-click a step | Opens it. The `roll_back` of its first click is taken back (`takeBackRoll()`), so the bar stays where it was; a step behind the bar is rolled to |
| Click a step | `roll_back` to it, and what it made is selected; later steps are faded (opacity 0.45) and the hint bar says "New steps go here · Roll to end to see the finished part" |
| The bar | A handle of 4 × 22 px after the last built step, dragged between the steps; "Release to build up to Extrude 1" while it moves |
| Roll to end | A small button ⇥ just after the bar, shown only while the part is rolled back |
| Drag a step | A thin insertion mark follows; it is red where `history_move` refuses, and the hint bar says "It cannot go here: Push-pull 1 needs a face made by Extrude 1"; releasing there changes nothing |
| Right-click | The menu SCR-MODEL-02.E9: Edit, Rename, Suppress or Switch on, Only when… (not for a sketch, nor for a step without a panel; [Conditions on features](conditions.md)), Roll back to here, Delete |
| Rename | A field over the name; Enter keeps the new name, Esc or a click elsewhere the old one |
| Delete a step others use | "Push-pull 1 uses Extrude 1. Delete it anyway?" with Delete, Suppress instead and Cancel (I7) |
| Hover | Small link marks on the steps that need the hovered one (E8) |
| A sketch that is not fully defined | A blue dot on it and on the first step built on it, tooltip "Sketch 1 is partly free" (E5) |
| Keys (A1) | Left and Right go between the steps and choose the step reached, as a click does, so the view [brings it into view](viewport.md#bringing-a-chosen-step-into-view); Enter edits, Space switches off or on, Ctrl or Cmd with Left or Right moves the step |

Suppress and move take all chosen steps with them when the step is one of them (`chosenWith()`), as one change; Delete takes one step. A switched-off step is grey with its name
struck through, tooltip "Suppressed · right-click to switch on". A change the core refuses leaves its reason in the hint bar until the next change of the project.

`HistoryMode` (`history_mode.h/.cpp`) is a workspace mode that only speaks for the timeline: its hint is `Timeline::hint()`, said also with hints off while
something is dragged or a change was refused. It is the smallest example of a mode that has nothing but a hint.

Suppress in the card of a failed step (DLG-MODEL-01.E5) is enabled now: `RepairMode::suppress()` sends `suppress_steps` for the step, and the card goes when
the rest builds.

## Pictures of the steps and Split view

**In the core.** The view `step_shapes` (`history/step_shapes.cpp`) builds the part once more with every step, also those after the rollback bar, through
the evaluator with `How::steps`, which keeps the body after each step in its `StepReport`; whatever the cache has already is not built again. For each
step it gives its state, the key of the shape of each body after it, the faces the step made or changed (R-HIST-011 C3: those whose name it made, those it
worked on, and those that are new or have another area than before it) and the step that made each face, and a `key` that changes only when the picture
would. A sketch makes no shape: it gets the bodies of the step before it and no changed faces. A failed step keeps the bodies as last built. Since a step
after the bar may be built here, the view is read apart, and `hc_fetch_shape_mesh(key, chord, angle, &mesh)` (A-API-1 P20) makes the mesh of one of those
shapes on any thread, with no context, from the cache that the whole app shares.
The view `coach` evaluates the same way: both take their `eval::How` from `stoppable_how` (`history/stoppable.h`), which
looks at the caller's stop after every step and builds no meshes.

**In the window.** `StepPictures` (`src/shell/step_pictures.h`) reads `step_shapes` for the part the timeline shows, after each change, in a `LatestJob`, and
fetches the meshes it does not have yet. It draws one picture at a time with a `Renderer` of its own, off-screen, at 160 × 110 px times the display scale,
from front, right and above, with one camera fitted to the box of the finished part, or of the sketches while there is no body (C1, C2, UXR-MODEL-003 C3);
the faces a step changed are drawn as selected, in the colours `changedFace` and `changed` of `ViewColours` (orange in every theme). A sketch step adds its
drawing as layers of the view over the shape before it (C9): `drawSketch()` (`sketch_canvas.h`), which `SketchInPlace` uses too, gives its plane's
rectangle, its regions and its shapes, drawn in `plane`, `accent` at 15 % and `accent`; an empty sketch is its plane alone. `StepPictures` reads each
sketch with `readSketch()` when the shapes come and keeps a hash of its drawing. A picture is kept in a `QCache` of 600 by the step's `key` (and, for a
sketch, that hash), the camera, the size and the theme (C4), so after an edit only the changed steps are drawn again.
Nothing is begun while a rebuild runs or while the new shapes are still being read (`mayDraw()`), and the steps in sight on the bar come first
(`Timeline::visibleSteps()`, C5). Pictures of the shapes from before the change would only be drawn a second time (V1, #393). Until its new picture comes, a step
keeps the old one with a small turning wheel (C6, S7).

`TimelineStep` (`timeline_step.h`) is a step of the bar: with pictures on, the picture shown at 128 × 88 px above the name; a failed step has a red frame,
a triangle and a cross over its last built shape, a step that is not built a grey dashed frame (C7, S3, S4). The small flat button "Show step pictures" / "Hide
step pictures" at the right end of the bar (E7) sets `Settings::showsPictures()`, which follows guided mode until the member chooses (C8). In a window lower than
`Timeline::LOW_WINDOW` (640 px at 100 %, scaled with the interface) the steps show no pictures and the button is hidden, whatever the setting, so the
view keeps its room; the setting is not changed, and the pictures come back when the window is high again (`Timeline::fitRoom()`, on the window's
resize, which a `WindowWatch` passes on). After every change of the steps, of the timeline's size or of the interface scale, `keepBarInView()` scrolls the rollback bar into sight
once all layouts are done.

`StepViews` (`step_views.h`) is the mode that joins them. After 500 ms on a step it shows the preview card SCR-MODEL-02.E6 in the lower-right corner of
the view, 12 px from its edges, or above the [status block](status-block.md) when that is shown: the picture at 240 × 165, the step's place ("Step 2 of 7 · Sketch 1"), its value, "Split view (V)" and "Click the step to roll
back to it". It goes 150 ms after the pointer has left both the step and the card (R-HIST-012 C1). V (View ▸ Split view) opens Split view for the hovered,
previewed or chosen step and closes it again; Esc closes it too.

`SplitView` (`split_view.h`) puts a second `Viewport`, made with `Without::ProjectBodies`, to the left of the 3D view, at the same width and with its camera
(S1), and a row above both: the place of the step, "… could not be built" for one that is not built (S2: the left pane then shows the last built step
before it), the chip "Cameras linked" / "Cameras separate" and "Close split (V)". The right pane is the 3D view itself, labelled "Finished part", or "Part
as rolled back" while the history is rolled back. While the cameras are linked each view follows the other's `cameraChanged()` (C5). The left view has a
layer that marks the step's changed faces in orange and takes every click, so nothing there can be edited (C6); a click on a face closes the split and
opens the step that made it with `Timeline::edit()` (C8). While it is open, a click on a step of the bar goes to `Timeline::setClickHandler()` and changes the
left pane only, with no roll back (C7). `WorkspaceFrame::arrangeFocus()` looks into nested layouts, so the order of the focus reaches both panes.

## Editing an earlier step

Built in #34 (R-HIST-013, R-HIST-014, R-HIST-015, SCR-MODEL-04, SCR-MODEL-02 S6, I3, I4).

**In the core** (`src/core/history/face_steps.cpp`, `replace_step.cpp`):

| Name | Kind | What |
|---|---|---|
| `step_settings` | view, `feature` | The step as its panel shows it again: `id`, `type`, `name`, `part`, `settings` (the arguments of its `add_` command) and `formulas` |
| `face_steps` | view, `body`, `face` | The steps behind a face, newest first, each once, its sketch last; a copy of a pattern or mirror lists that step and then the steps of the original (R-HIST-015 C1, C2). Each entry has its key value as the timeline shows it |
| `replace_step` | command, `feature`, `type`, `settings` | Gives a step all the settings its panel shows, in one undo step: it clears the step's settings and formulas and applies `edit_<type>`, so it works for every type that has an `edit_` command |

**In the window** (`src/shell/step_edit.h/.cpp`, `face_menu.h/.cpp`, `used_by.h/.cpp`):

- `StepEdit` is the workspace mode that opens a step again, from a double-click in the timeline (`Timeline::editWanted`), Edit in the timeline's menu or
  Edit on a face. A sketch opens as a sketch; another step opens in the panel of the tool that says it can (`ModelOperationMode::opens(type, tool)`).
  A step no panel opens is selected and shown, as before.
- `EditBanner` is the amber band over the view, "Editing step 3 of 9 · Sketch 1" with Back to latest, and the step's button in the timeline gets an
  amber frame (`TimelineStep::isEdited()`). Neither shows for the last step of the part. The banner is announced once when it comes. Its text is a `ShortLabel`: where the window is too narrow for it
  (200 %, wide letters, the two switches of a sketch beside it) it ends in "…" and the tooltip has all of it (#285).
- `ModelOperationMode::editStep()` reads `step_settings`, starts the tool and calls the tool's `load()`, which fills the panel and the picks; what the
  panel then shows is kept as the settings it was opened with. OK or Back to latest sends `replace_step` only when the panel shows something else, so one
  opening is one undo step whatever was typed in between. Back to latest then also moves the bar to the end. While a step is open again the ghost is not drawn: the model shows the step as it was until
  OK. When the rebuild says the step cannot be built, the question "Keep the changes to Extrude 2?" offers Keep (the step stays red, the last good
  model shows), Discard (undo) and Cancel (undo, the panel stays open with the reason).
- The tools that open their steps: Extrude (of regions), Revolve, Sweep, Loft, Hole, Fillet, Chamfer, Pattern, Mirror and Combine. They do not open,
  and select the step instead: an extrude of a box without a sketch, a pattern of steps, a mirror that is no longer linked, and an idler end.
- `FaceMenu` adds Edit to the right-click on a face: the steps of `face_steps` as "Fillet 1 — r_top", newest first; pointing at an entry lights the faces
  that step made, a click opens it with the banner.
- `UsedByStrip` stands under the toolbar while an open sketch has steps built on it, directly or through others (`builtOn()` from the `needs` of the
  view `history`): a chip per step in build order. A chip of a failed step is red with ⚠ and the reason after the chips, one of a step not built is
  grey, and every chip turns a small wheel while the model is built. Chips that do not fit are behind "+n", whose menu lists them. A chip finishes the
  sketch, opens the step's panel and opens the sketch again when that panel closes.

## The finished part while sketching

Built in #35 (R-HIST-016, R-HIST-017, SCR-MODEL-04 E3, E6, S3 to S5, I3).

**A drag never waits for the model.** `SketchPace` (`src/shell/sketch_pace.h/.cpp`, a member of `SketchHelpers`) runs each move of a drag in a
sketch through `Project::executeLater` (`hc_execute_later`): the document changes and the sketch is drawn at once, but the rebuild waits. It is asked
for (`hc_request_rebuild`) 150 ms after the last move and when the drag ends or is given up; every other change of the document (a typed value, an
undo) rebuilds at once, as before. While a rebuild waits, the views that need the shapes of the bodies answer `HC_BUSY` and the pictures of the
history are not read (`StepPictures`), see [Rebuilding the model](rebuilding.md#who-may-wait).

**A large part waits for the end of the drag (R-HIST-017).** `Project::rebuilt(ms)` gives the time from the request to the bodies in the view (the
rebuild in the core and the fetch of the meshes). `SketchPace` counts only the rebuilds it asked for: one over 1,000 ms switches it to rebuilding on
release, two in a row under 500 ms or an opening of a sketch (`reset()`) switch it back. While on release, `SketchMode::hint()` puts "Large part: it
rebuilds when you let go" before the hint of the shapes, for everyone, whether or not the hints are on.

**Result / At this step.** `FinalResult` (`src/shell/final_result.h/.cpp`, owned by `StepViews`) puts the switch, two small buttons, into the amber
banner before Back to latest (`EditBanner::addControl`). It shows while the open sketch has steps built on it (`StepEdit::usedBy()`), and each opening
starts at Result. At this step gives the view a stand-in (`Viewport::setStandIn`): the bodies after the step just before the first one built on the
sketch, from `StepPictures`, in place of the bodies of the part; the model, the rollback and picking are untouched, and `Viewport::bodies()` still
gives the model. Until the pictures are read the view keeps the part. It takes away only a stand-in of
its own: the view has one place for it, and the parts pulled apart by [Test fit](test-fit.md) stand there too (#368).

**The old outline.** When a sketch opens, `FinalResult` keeps the scene of the bodies. After each rebuild it takes the edges of that scene that the
bodies no longer have (endpoints compared at a thousandth of a millimetre, in either order) and draws them as dashes (`render::dashes`, a dash of a
sixtieth of the part, 0.2 to 5 mm) through the part, in the colour of the edges, at the rank `FinalResult` of the view's layers. At this step, hiding
the bodies and finishing the sketch hide it. A step that fails leaves the last good bodies in the view, so the part stays as it was and its chip in
the Used by strip turns red.

## Tests

| Test | What |
|---|---|
| `tests/core/history_test.cpp` | R-HIST-008 TC-1 (as three steps: sketch, extrude, push-pull), TC-2, V1; R-HIST-009 TC-1, TC-2 and V1; the bar through a file and the view |
| `tests/shell/timeline_test.cpp` | The bar in the window: empty part, click, insert at the bar, dragging the bar, suppress, refused and made moves, keys, delete with I7, the dot and R-HIST-008 TC-3, the menu |
| `tests/shell/viewport_repair_test.cpp` | `suppressSkipsIt`: Suppress in the card |
| `tests/shell/rebuild_test.cpp`, `workspaces_test.cpp` | The marks and the selection on the timeline, which shows one part at a time |
| `tests/core/step_shapes_test.cpp` | The view `step_shapes`: steps after the bar, changed faces, the makers of faces, keys that change only with the picture, `hc_fetch_shape_mesh` |
| `tests/shell/viewport_step_views_test.cpp` | R-HIST-011 and R-HIST-012 in the window: only changed steps drawn again (V1), one camera and the orange in the right place, nothing drawn during a rebuild and those in sight first, failed and not built steps, hiding the pictures, the preview after half a second, Split view (labels, linked cameras, another step, V and Esc, rolled back) and that its left pane cannot be edited; three of them a second time at 200 % |
| `tests/core/face_steps_test.cpp` | The views `face_steps` (R-HIST-015 TC-1) and `step_settings`, and `replace_step` with its undo |
| `tests/shell/viewport_step_edit_test.cpp` | R-HIST-013 TC-1 to TC-3 (with a pocket in place of Shell), R-HIST-015 TC-2, and every tool opening its step again |
| `tests/shell/viewport_used_by_test.cpp` | R-HIST-014 TC-1 to TC-3 (a Pattern and a pocket in place of Shell) |
| `tests/shell/viewport_final_result_test.cpp` | R-HIST-016 TC-1 to TC-3 and R-HIST-017 TC-1 (a pocket cut by a second sketch in place of Shell, slowed by a probe of the core); also at 200 % |
| `tests/core/hc_api_test.cpp` | `a_rebuild_that_waits`: `hc_execute_later`, `hc_request_rebuild`, the busy views |
| Screen SCR-MODEL-03 (`tests/shell/screens/model_split.cpp`) | Split view on a block with three pockets, in the themes and scales of the screens test |
| Screen SCR-MODEL-04 (`tests/shell/screens/model_edit.cpp`) | The sketch of the first of two pockets open again: the banner, the switch Result / At this step, Back to latest and the Used by strip, in the themes and scales of the screens test |

## Known limits

- **Not built from SCR-MODEL-02:** the tool icons of the steps (E1).
- **Older tests use pockets and patterns** where their test cases name a shell; they were written before [Shell](shells.md) was built.
- **Editing an earlier step (#34):** the model does not follow the panel while a step is open again; it changes at OK or Back to latest. A chip of the
  Used by strip finishes the sketch and opens it again after the panel, rather than keeping it open behind it. Hovering a red chip gives the reason as
  a tooltip, without Fix (SCR-MODEL-04 I4). A face in the left pane of Split view still only opens sketches.
- **R-HIST-006:** a picked part is not checked to exist before the step, and while picking the view shows the whole model, not the part just before the step.
- **R-HIST-010:** the card's [error coach](hints-and-coach.md#the-error-coach) looks for a size that builds, but only for the size of a fillet or
  chamfer and the wall of a shell, not for a distance or a depth. It halves the range in steps of 0.5 mm or 1/32 in for up to 0.9 s; the requirement
  says at most 8 tries within 2 s (C2). No chamfer is offered in place of a fillet (C5).
- **R-HIST-011:** the step pictures do not wait for [previews](rebuilding.md#previews), so C5 waits only for a rebuild. A sketch is read again for its picture after every change of the project,
  on the window's thread.
- **R-HIST-012:** section and measure are not built in either pane (C6); a face in the left pane opens a sketch for editing, but another step is only
  shown where it is, as a double-click on it does (#34). SCR-MODEL-02 has no screen in the screens test, so its pictures are checked only by
  `viewport_step_views_test`.
- **R-HIST-016 (#35):** no frame times are measured (V1); the test checks that each move is drawn before the next. The old outline compares edges, so an edge that only moved along itself is not dashed.
- **R-HIST-017 (#35):** checked with a slowed pocket, not with the toaster model.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-17 | The page, as built (#32) |
| 2 | 2026-12-17 | As built (#33): pictures of the steps, the preview and Split view |
| 3 | 2026-12-17 | The button of the pictures is "Show step pictures" / "Hide step pictures" (#38); C8 and E7 now say what a low window does |
| 4 | 2026-12-18 | The timeline hears the window's resize through `WindowWatch`, as the toolbar does; nothing visible changed (#238) |
| 5 | 2026-12-18 | As built (#34): editing an earlier step, Edit on a face and the Used by strip |
| 6 | 2026-12-20 | As built (#35): the rebuild after a pause, on release for a large part, Result / At this step and the old outline |
| 7 | 2026-12-20 | A step off by its condition is grey with the Off mark, and Only when… on the menu opens its panel at the Condition row ([Conditions on features](conditions.md), #46) |
| 8 | 2026-12-21 | `step_shapes` and `coach` share `stoppable_how`; nothing changed in what they do (#64, refactor) |
| 9 | 2026-12-25 | The pointer and key handling of the timeline, with dragging, is in `timeline_input.cpp`; nothing changed in what it does (#356, refactor) |
| 10 | 2026-12-27 | Shell exists; the queued refactor of the history view (audit, #371) |
| 11 | 2026-12-28 | Step pictures that come late no longer take the pulled-apart parts out of the view (#368) |
| 12 | 2026-12-28 | Step pictures wait until the new shapes are read, so that none is drawn twice (#393) |
| 13 | 2026-12-30 | The limits of the failed-step card as built: the coach finds a size that builds and Edit opens the step (audit, #402) |
