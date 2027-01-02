---
title: Adding a feature
---

# Adding a feature

Which files a new command, view, sketch tool, feature type or workspace mode touches, as the code on `main` is built. It is a map to the pages that
explain each part; it realizes A-DOC-1, A-API-1, A-EVAL-1 and A-UI-1 as far as they are built and holds no requirement of its own. A feature that is
next in the queue (Hole, Fillet) is usually several of the rows below at once; the last table puts them together. Extrude (#29) and Revolve, Sweep
and Loft (#30) are the built examples.

Nothing in the list needs a change in `include/hackcad/hc_api.h` except a new view or command that should be named in its comment: commands and views
are JSON, and the C functions stay as they are. A new command or view does not change the version of the schema. A new C function is the exception, for
data that is not JSON: a view names a mesh by a key, and a function such as `hc_fetch_shape_mesh` makes it (A-API-1 P20, an item of the specification
first).

## What the build finds by itself

- `core/` and `src/shell/` files are named one by one in `CMakeLists.txt` (`hackcad_core`, `hackcad_shell`); a new file is added there, and a header
  alone too, so that `build.header_self_contained` compiles it.
- Test files are named one by one in `tests/CMakeLists.txt` (`core_tests`, and `hackcad_add_shell_test(<program>)` for a Qt Test program), except
  `tests/shell/screens/*.cpp`, which is found by a glob ([Screens and mockups](screens.md)).
- The two checks that every new file passes without being asked: `lint` (clang-tidy; skipped without it) and `build.portable_names`, which refuses a
  function named like one of POSIX or Windows (`write`, `open`, `index`, `near`, ...); see [Build and libraries](build.md#tests).
- Not a check, but the compiler says it less clearly: in the shell and its tests `slots`, `signals` and `emit` are Qt's words, and `near`, `far`,
  `small` and `interface` are macros of Windows headers (`cmake/portability_prelude.h` defines them on the other platforms too), so none of them can name a variable or a function; a fixture that derives from `Drawn` must not name a member `tool()` or `at()`, which hide its own.
- A `FloatingCard` that watches another widget (the view, to follow its size) returns false for that widget before it calls
  `FloatingCard::eventFilter`, which takes the arrow keys for the card's buttons: else Alt+Up no longer moves a size label in the view
  (`viewport_dimension_test` finds it).

## A new command

A command is a function `Outcome (const Model &, const json::Value &args)` in the table `commands()` of a module of the core, with its rule in the schema.

| Where | What |
|---|---|
| `include/hackcad/hc_schema.json` | `command:<type>` with its arguments, and its name in the list under `command` |
| `src/core/<module>/commands.cpp` (a table `commands()`) | The function. Arguments are read with `core::sketch_args` (`src/core/sketch/args.h`: `text`, `names_in`, `point_of`, `pair`, `problem`, `Outcome`, `Changed`); a change of a sketch goes through `with_sketch()` or `with_work()`, one of a part or feature through `with_part()` or `with_feature()` of `project_commands.h`. A command of a step says `using namespace command_support;` (`src/core/command_support.h`), which brings these names and `step_type()`, `is_sketch()`, `part_id_of()` and `not_of_type()` |
| `tests/core/examples/<module>.h` | An example of it, in an order in which the commands of the module can run in a new document; `every_module_has_examples_of_its_commands` and the schema test fail until it is there |
| `tests/core/walks/<module>.h` | A change that makes it, for the random walk of undo, redo and replay, and the module's `Walk` in `walks/all.h`; `schema.every_module_has_a_walk` fails by the module's name until the entry is there, and the walk test names the module and the command it leaves out (#225). A change that alters which features later draws pick (rolling a part back, moving steps) acts only in the last steps, in the place of a command that came anyway, as `walks/history.h` does after step 496: earlier it changes which changes other modules make, and their walks then miss some |

A command that takes a face or an edge of a body by name, or finds one from the bodies, says so in the same table, as a third field beside its
function: `{"relink_edge", &relink_edge, &always_needs_bodies}`, or a function of its own that is given the arguments as they were sent, as
`add_sketch` (only `onto` a face or attached to one) and `draw_shape` (only `across` a face) have. `hc_execute` then waits up to 100 ms for a rebuild
that runs and answers `HC_BUSY` after it (A-API-1 K5); nothing in `hc_api.cpp` names commands. `what_names_faces_or_edges_says_it_needs_the_bodies`
(`tests/core/schema_test.cpp`) fails when a command whose rule refers to `face_name`, `edge_name` or `edge_names` does not say so (#226).

The details, and a new module, are in [Document store and C interface](document.md#modules-who-owns-a-command-or-a-view).

## A new view

A view is a function in the table `views()` of a module, with `query:<view>` (its arguments) and `view:<view>` (its answer) in the schema.
`every_view_is_in_the_schema` (`tests/core/query_test.cpp`) fails until both are there; the table of views in [Document store and C interface](document.md#reading-the-model-hc_query) and the list in the comment of `hc_query` in `hc_api.h` are written by hand. A view that
answers what a command would do goes through `with_sketch_view()`. A view that gives faces or edges of the bodies on the screen has `true` as a third
field in the table (`{"repair", &read_repair, true}`) and answers `HC_BUSY` at once while a rebuild runs; the same schema test fails when a view whose
`view:<view>` refers to `face_name` or `edge_name` lacks it (only `sketch` is let off: it gives its attachment as written). A view that can take seconds
and is read beside the window is also in the table of views read apart of its module, the fourth field of its line in `src/core/modules.cpp` (the
sketch module's is `apart_views()` in `sketch/views.cpp`; `core::apart_views_of()` joins them and refuses a name two modules use), and the shell reads it with
`Project::queryApart()` and `Project::readApart()` on a `LatestJob`; a module with no such view gives none, and one that has gives its table (as `history`
does for `step_shapes`). The comment of `hc_query_apart` in `hc_api.h` lists them too ([Window and projects](window.md#state-and-threads); the example is `sketch_clash_ways`
in [Rules of a sketch](sketch-rules.md#when-a-rule-clashes)).

## A new tool for a model feature (Extrude, Hole, Fillet)

The tools of every project type are listed from the start and are disabled until somebody builds them. The files:

| Where | What |
|---|---|
| `data/profiles/*.json`, `data/catalogue.json` | The tool is in the toolbar of the types that have it, and its name is in the catalogue. All the model tools already are; a new group or shelf must be added to `catalogue.json` first, or it is left out ([Units and project types](units-and-types.md)). A tool that is in no toolbar of a type is still in the search and in More with "Show all tools". A tool added to a toolbar can take the room of the picture toggle: `picture_toolbar_test` (`aCrowdedRowHasTheToggleSmall`) and `tool_bar_test` measure the 3D print row, which is why Sweep and Loft are on the machining toolbar only (#30) |
| `src/shell/tool_words.cpp` | Its line, its `brief` of three to five words for the card on the toolbar (`wordProblems()` lists a tool without one, or without a picture, and `picture_toolbar_test` fails on it; a tool whose picture is still to be drawn is in that test's waiting list, and the card shows the first letter of its name), other names for the search, key, picture name `tool-<id>`, what selection it can use (`uses`), what it asks for first (`asks`) and what it is called while only flat faces are selected (`onFlatFaces`: Extrude is Push-pull then); `ToolRegister::needs()`, `whyNot()` and `showTool()` read it, and nothing in `tool_register.cpp` names a tool |
| `src/shell/pictures_tools.cpp` | The picture `tool-<id>` (all rows with its name, the first at the back), drawn for a 56 × 40 px card and a 112 × 80 px hover card; take it off the tool's place in the waiting list of `picture_toolbar_test`. Toolbar, hover card, menus and the command search all draw it, through `pictureIcon()` |
| A mode (below), see [To build a tool](window.md#to-build-a-tool) | `host.tools.build(id, start, end, owner)` makes the tool work: `start` runs when it is chosen, `end` when it ends without a result, as with Esc. Built: `sketch` (`SketchMode`), `parameters` (`ParametersMode`), `revolve`, `sweep` and `loft` (one `ShapeMode` each, its `Kind` choosing what it asks for, with one `ShapePanel` and the ghosts of `shape_ghost.cpp`; a region or a face under the pointer is found by `visibleRegionAt()` and `faceAt()` of `region_pick.h`, which Extrude uses too) and `extrude` (`ExtrudeMode`, the example of a model tool: it is also a `ViewLayer` of rank `ModelTool` that picks regions and faces over the model, keeps its fields in a panel in the properties, which it opens over the view in a narrow window with `ModeHost::openProperties`, again after the window became narrow or wide (`ModeHost::onNarrowChanged`), and closes again; its fields scroll above OK and Cancel when the window is low, and reads the core through views). Extrude and the shape tools derive from `ModelOperationMode` (`model_operation_mode.h`), which does all of that but the picking, the panel and the arguments: a new tool of the Model tab that adds one step from a panel derives from it too |
| A card over the view | Derives from `FloatingCard` with `Edge::Line`, as `MatchingCard` ("Select the matching one too?") does; its object name is not `SCR-...` with a dot unless the clause it shows is an E clause, which the screens test checks |
| Something in the view worth counting | `StatusBlock::add()`: a count in the pill of the lower-right corner and, when it helps, a section in its list; see [The status block](status-block.md#to-add-a-count-and-a-list) |
| `src/shell/model_selection_mode.cpp` | Not changed: it speaks last, so the mode of the tool wins over it |
| `tests/shell/` | A Qt Test program for the mode, with `hackcad_add_shell_test`, named `viewport_<tool>_test` when it draws, so that it is skipped without a graphics device, with a second run at 200 % and both in `RUN_SERIAL` (`viewport_extrude_test`); `tool_bar_test` and `command_search_test` read the tools by their names (`unbuiltToolsSaySo` lists the built ones), `frame_texts_test` the texts of each state; its screen in `tests/shell/screens/` (`model_extrude.cpp`; `model_shapes.cpp` shows three tools on one screen, whose panel names its parts `SCR-…` only while it is shown, `ShapePanel::nameParts()`, since each built E clause needs exactly one visible control of its name) |

## A new workspace mode

Write a class with `QObject` first and `WorkspaceMode` second, override what it has to say (its bar, hint, status, Esc, menu items, search entries), end its
constructor with `join(host.modes)`, and add `new XMode(host);` to `buildModes()` in `src/shell/workspace_modes.cpp`. Neither `WorkspaceFrame` nor
`StartWindow` changes, and `ModelSelectionMode` stays last (`joinLast()`). Files: its `.h` and `.cpp` in `CMakeLists.txt`, and
a test in `tests/shell/` (`workspace_modes_test` shows one with fakes). A mode that only joins parts of the window and adds an action or a key is small too: `StepViews` (#33) holds the pictures, the preview card and the Split view,
puts Split view into the View menu with `menuItems()` and closes it on Esc with `wantsEscape()` and `escape()`. A mode that only speaks for a part of the window is a few lines: `HistoryMode` gives the hint of the timeline, `announce()`s when the timeline's `hintChanged` comes, and says with `hintIsNeeded()` when its hint is shown also with hints off. A new workspace (a tab) is another thing: the five tabs are listed in `WorkspaceTabs`
(`workspace_tabs.cpp`), not in the project types; see [Window and projects](window.md#regions-and-workspaces).

## A new tool in a sketch

| Kind | Core | Shell | Tests |
|---|---|---|---|
| A tool that **draws** a shape (the model is Slot, Polygon, Ellipse) | `hc_schema.json` (`shape` of `draw_shape`, its `points` and `values` in the description); `src/core/sketch/shapes.h`, `shapes.cpp` (the entities and the rules it brings, `figures.cpp` for the outline of its picture), and `curves.h/.cpp` if it is a new kind of entity, which then reaches `gcs_model`, `gcs_rules`, `fits`, `measure`, `dimensions`, `offset`, `trim`, `mirror`, `missing`, `sketch_json` and `sketch.cpp`, as `ellipse` shows | `sketch_bar.cpp` (the button, its hint and keys: the tool is enabled when it has a `use`), `sketch_tools.cpp` (the list of tools in `has()`), `sketch_shape.cpp` (its points and hint), `sketch_glyphs.cpp` (its icon) | `sketch_shapes_test` (all shapes), `sketch_commands_test`, `viewport_drawing_test`; the pictures of SCR-SKETCH-01 if its look is in a mockup |
| A tool that **changes** shapes (Fillet, Offset, Trim, Mirror) | `hc_schema.json` (the `tool` of `edit_sketch` and `sketch_edit`); a function in the table of `sketch/edit.cpp` and its own file | `sketch_edits.cpp` (`has()`, the clicks), `sketch_bar.cpp` | `sketch_<tool>_test`, listed in `tests/CMakeLists.txt`; `viewport_edit_test` |
| A **family** of tools of its own (as Dimension, or Project ▸ From part) | what it asks; a view that lights up part of a body gives its edges by number and has `true` in the table, as `feature_edges` | in an open sketch the view finds nothing of the model by itself, so a tool that takes from it calls `Scene::pick()` and lights the hit in `draw()`; a class that implements `SketchTool` (`sketch_tool.h`), a member of `SketchHelpers` and one `add()` in its constructor; in `sketch_bar.cpp` a button, or an entry in the menu of one (`makeProjectMenu()`: the menu is on the button's action, and `ToolStrip::CLICK_TOO` on it keeps a click on the button for its own tool), a search entry, and in `showTool()` which button is checked while it is on. A card it opens over the view is a member of the family (`SketchFromPart::m_card`), as the view outlives the helpers | `viewport_family_test` shows the mode asking a family it does not know; `viewport_<name>_test`; see [Sketches on planes and faces](sketches.md#families-of-tools) and [Projected edges](projected-edges.md#by-name-project-from-part) |
| A kind of **rule** | [Rules of a sketch](sketch-rules.md#to-add-a-kind-of-rule) | the same page | the same page |
| A **panel** for what is selected, with no tool on (as Corners) | a command and a view in `sketch/<name>_commands.*`, listed in `commands()` of `sketch/commands.cpp` and `views()` of `sketch/views.cpp`; what the sketch keeps beside its entities goes in `Sketch` and `sketch_json.cpp`, and is erased in `with_drawing()` when it is optional. A part that has to follow every change of the sketch hooks into `with_sketch()` and, for new parameter values, `with_sizes()` (`with_corners()`, `resized_corners()`) | a `SketchCorners`-like member of `SketchHelpers` that reads the view and is a `ViewLayer` for what it draws in the view, told by `SketchMode` whether a tool is on; the panel itself is made by `SketchPart` and put into the Properties with `host.properties.insertWidget()` above the rules | `sketch_<name>_test`; `viewport_<name>_test` in a window of 1600 × 1000, since a window less wide than 1440 px has rails instead of the side panels; offscreen `QApplication::widgetAt()` finds nothing, so tests use `window()->childAt()`; a widget added to a layout that is already shown needs `show()`. See [Corners of a shape](corners.md) |

## A new type of step (a feature that makes a shape)

A feature in the document is a `core::Feature` with a `type` and `params` (`src/core/model.h`); a step is what the rebuild computes from it.

| Where | What |
|---|---|
| `src/core/features/<type>.h/.cpp` or `src/core/eval/` | The pure function from its inputs and settings to a `kernel::Result<kernel::Made>`, and the names of its faces; see `extrude.cpp`. Revolve, Sweep and Loft have theirs in `eval/model_shapes.cpp` and their reads in `eval/model_shape_reads.cpp`, beside those of Extrude; Hole has its own `eval/model_holes.cpp`, with what it is in `features/hole.h` and its library of sizes in `features/hole_sizes.h` ([Holes and threads](holes.md)). A step that is built but worth a look (a thread too fine to print) sets a check that the ghost shows in amber and the step still adds |
| `src/core/kernel/` | The operation, if the kernel adapter lacks it (`revolve.cpp`, `sweep.cpp` with `path.cpp` and `follow.cpp`, `loft.cpp`, the shared outline of a region in `outline.cpp`: an operation on one profile starts with `plane_and_face()` and passes its solid through `oriented_solid()` and `checked()`). Only this folder includes Open CASCADE. A new `kernel::Error` gets its name in `name()` (`solid.cpp`), its advice in `evaluator.cpp`, and the count of `kernel_errors.every_error_has_its_own_name` goes up |
| `src/core/eval/steps.cpp` | One entry in `registry()`: its version, its function, its `sizes` (the settings of the feature that are lengths and may be formulas), `either_way` (those of them that may be below 0), its `place` (where `plan_of()` puts its step: `own_body` for a body of its own, `onto_body` after the steps of the body that `references["body"]` names, or a function of its own that picks one, as `place_extrude` does by the operation) and `read` (what else the step takes from its feature and the model: regions of a sketch, faces, the body it goes onto, the bodies it `uses`; it evaluates no shape). **Raise the version when the same inputs give another result** ([Rebuilding the model](rebuilding.md#steps-keys-and-the-cache)). The entries: `extrude` (version 3, sizes `width`, `depth`, `distance`, `distance2`, `offset`, the last either way) and `push_pull` (version 1, `distance` either way, `onto_body`), in `src/core/eval/model_steps.cpp` (the functions) and `model_reads.cpp` (the reads); `revolve`, `sweep` (size `diameter`) and `loft`, all version 1 and placed by `place_extrude`, which also takes their operation, in `model_shapes.cpp` and `model_shape_reads.cpp`. A setting that is no length, as the angle of a revolve, is put into the step's values by its `read` |
| `src/core/eval/plan.cpp` | Not changed: `plan_of()` makes a step of every feature whose type is in the registry, works out its `sizes` into values in millimetres, calls its `read` and hands it to its `place`. A type that changes a body before it (Fillet, Hole, Push-pull) takes `onto_body`; a body it takes a face from goes into `Step::uses`, so that the body it changes is rebuilt after that one |
| `src/core/naming/` | What its faces and edges are called ([Names of faces and edges](naming.md#what-a-new-type-of-step-supplies)); `tests/naming/steps.cpp` and its corpus |
| `src/core/params/sizes.cpp`, `params/edits.cpp` | Not changed: `size_of()` reads the `sizes` of the type, so each can be given by a parameter or edited in place. Its commands pass the same list to `params::take_formulas()` (`extrude_commands.cpp` reads `registry().at("extrude").sizes`) |
| A module `src/core/features/<type>_commands.*` | Its commands, and one line in `src/core/modules.cpp`; [A new command](#a-new-command). Several types that one tool makes may share a module: `add_push_pull` and `edit_push_pull` are in the extrude module, with its views `face_name` and `matching_regions` (`extrude_views.cpp`) |
| `src/shell/rebuild_state.h`, `repair_state.h`, `model_tree.cpp`, `timeline.cpp` | What the tree, the timeline and the strip say of a step that failed or needs repair; the timeline shows the step with its key value from the view `history`, which is the first of its settings `distance`, `radius`, `size`, `thickness`, `width` (`key_value()` in `history/views.cpp`); a type whose key value has another name is added to that list |
| `src/core/history/history.cpp` | Not changed: `needs_of()` finds what a step needs from the faces, edges, sketches, planes and bodies its settings name, so moving and suppressing it work at once; it is built only when the rollback bar stands after it (`plan_of()` stops at `Part::marker`), and every command that adds a feature through `append()` puts it at the bar ([The history of a part](history.md)) |
| `tests/core/` | Nothing to add for the registry: `eval_plan.every_type_states_its_sizes_and_where_its_step_goes` (`eval_test.cpp`) takes every registered type, gives each of its `sizes` 10 mm, and fails by the type's name when it has no `place`, its step is not placed as one body, the parameters cannot read a size, it puts a value that is not one of its sizes into the step without a `read`, or its function reads a setting it does not state. Then `eval_test`, `eval_worker_test`, a test of the function itself (`extrude_test.cpp`), `kernel_test.cpp` for a new operation; `files_test` and the samples in `tests/core/samples/` if the file format changes |

## Putting it together: a feature such as Extrude, Hole or Fillet

1. The A- and R- items, and the screens, are in the documents first; the issue names them.
2. Core: its function and its one entry in `registry()` with its sizes and place, commands and views, one module line, schema, examples and walks.
3. Shell: its tool line and picture, a `WorkspaceMode` that calls `tools.build(...)` and builds its bar, hint and card, listed in `buildModes()`; an entry in
   `tool_guide.cpp` with its steps and short hints, or `guided_mode_test` fails, and `hasPicked()` (`hasOwnPick()` in a `ModelOperationMode`) for the picks they
   name ([Guided mode](hints-and-coach.md#guided-mode)); a field for a
   number is a `ValueField` ([Window and projects](window.md#a-field-for-a-value)).
4. Tests of each part, and a mockup check if the feature has a screen ([Screens and mockups](screens.md)): a part of a screen that is now built goes in
   `tests/shell/screens/built.json`, and after its E clauses change as built, `python3 tools/screen_clauses.py` copies them, or `screen_clauses` fails.
   Each built E clause needs exactly one visible control of that name: a part that repeats (a row for each group) is named on its holder, and the
   controls inside it are given as `{"in": "E3"}`; one shown only in a state is given as `{"state": "…"}`, the state the screen's file names. A state that no E clause shows (an empty list, S1) goes in `pictureStates` of the screen's file, so that it is pictured too.
   Every text in quotes in an E clause is something the control must show, its tooltip not counted: a tooltip is written there without quotes, or the text is given under `"except"` with the reason.
   A choice of the member goes in `Settings` with its own signal, never in the project; the part of the window that shows it listens to that signal.
   A switch that leaves something out of the view for a while hides it in what `Viewport::scene()` gives, not in the project: the bodies hidden in a sketch
   (`setShowsBodies()`) are then neither drawn, hovered nor picked, and the model is kept and rebuilt behind them. Code that has to know the whole model
   (the middle of it, fitting) reads the view's own scene, not `scene()`. A tool that picks from what is hidden turns it back on while it is on
   (`SketchPart::showBodies()`).
   What is shown *in addition*, and has no body, does not go through `scene()`: a selected sketch (#229) is drawn by a `ViewLayer`
   (`SketchInPlace`, rank `SketchInPlace`) that adds `render::Layer`s and `render::Label`s to the picture in `draw()`. Such a layer
   counts its layers against `render::LAYERS` (32 in all) and draws no more than fit. An item of the selection that is not a body
   (a sketch is `Kind::body` with the sketch's ID) must be kept by `Viewport`'s `bodiesChanged` handler, which otherwise drops what
   the new scene does not hold (`isSketch()` there). The model tree and the Sketches tab mark the one selection in both lists
   (`ModelTree::showSelection()`).
   Something drawn in the view that gives way when there is no room for it (the marks of a sketch, #228) decides it where it is laid out, keeps its
   thresholds as named constants in one header (`markRoom` in `mark_room.h`, in pixels at 100 %, through `scaled()`), and says how much it left out
   with a signal sent after the picture; the label in a bar that shows it listens through a queued connection, since the picture is drawn while Qt
   paints. A test reads it after `layOut()`, and a screen state that shows such a label waits for it to come (`small on screen` in
   `tests/shell/screens/sketch.cpp`).
   A choice that follows another until the member makes it (pictures follow guided mode) reads `m_profile.value(NAME, other)` and always stores what was
   chosen: `ProfileStore::value()` gives the fallback also when the stored value has another type, so a fallback of `QJsonValue::Undefined` never sees one.
   A test that reads which children of a scroll area are in sight sends the posted `LayoutRequest` first (`Timeline::settle()`): the area sizes its widget
   only then.
   Anything that makes a bar round the view higher by default makes the view lower in every test that measures it at 1280 × 800 and at 175 or
   200 %: give it way in a low window (the timeline's pictures go below 640 px at 100 %), and switch it off in a test that needs the old view.
5. Pages: its own page here or a section of the nearest one, a line in [Architecture](index.md), and the table of views or commands of
   [Document store and C interface](document.md) if either changed.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-17 | The page, from the audit of #221, written from the code at `main` |
| 2 | 2026-12-17 | As built (#226): a command or view that needs the bodies, and a view read apart, are declared in the module's own tables |
| 3 | 2026-12-17 | As built (#224): a type of step states its sizes and its place in `registry()`; `plan.cpp` and `sizes.cpp` no longer name `extrude` |
| 4 | 2026-12-17 | As built (#225): the document tests name the module with no walk, and the module and command a walk leaves out |
| 5 | 2026-12-17 | As built (#25): step 4 names `built.json`, `tools/screen_clauses.py` and where a choice of the member is kept |
| 6 | 2026-12-17 | As built (#29), from Extrude and Push-pull: `read`, `either_way` and `onto_body` of a type of step, two types in one module, `ToolWords::onFlatFaces`, `ExtrudeMode` as the example of a model tool, `ModeHost::openProperties`, a card from `FloatingCard`, the shell test and its screen |
| 7 | 2026-12-17 | As built (#26), from the Corners panel: a panel for what is selected in a sketch, a part that follows every change of the sketch, a part of a screen that repeats, and what shell tests of the Properties need |
| 8 | 2026-12-17 | As built (#32), from the history timeline: the timeline is `timeline.cpp`, a new type of step is moved, suppressed and inserted at the bar without changes to `history/`, a walk that reorders acts late, `HistoryMode` as a mode with only a hint; a text in quotes in an E clause is shown by the control |
| 9 | 2026-12-17 | As built (#37), from Project ▸ From part: a family of sketch tools reached from a menu on a button (`ToolStrip::CLICK_TOO`), with its card as its own member and a view that gives edges to light up; Qt's words that cannot be names; `pictureStates` for a state that no E clause shows |
| 10 | 2026-12-17 | As built (#33), from the step pictures and Split view: a C function for a mesh named by a view, a module's views read apart, a mode that adds an action and Esc, a choice of the member that follows another, a scroll area in tests |
| 11 | 2026-12-17 | As built (#38), from the picture toolbar: a new tool needs a `brief` and a picture, or it stays in the waiting list of `picture_toolbar_test` |
| 12 | 2026-12-17 | As built (#230), from the bodies switch: a switch that leaves something out of the view hides it in `Viewport::scene()`, and a tool that picks from it shows it again |
| 13 | 2026-12-18 | As built (#229), from the sketch in place: something without a body that is shown in addition is a `ViewLayer`, not part of `scene()`; the layer budget; a selection item that is not a body survives a rebuild |
| 14 | 2026-12-18 | As built (#228), from the marks that give way: thresholds in one header, a count sent after the picture, `far`, `small` and `interface` cannot be names |
| 15 | 2026-12-18 | As built (#30), from Revolve, Sweep and Loft: three types in `eval/model_shapes.cpp`, a value that is no length set by `read`, a new kernel error, one mode for three tools, shared picking in `region_pick.h`, a screen of three panels that name their parts while shown, a tool that crowds the toolbar |
| 16 | 2026-12-18 | Refactor (#237): a kernel operation on one profile starts with `plane_and_face()` and orients its solid with `oriented_solid()` |
| 17 | 2026-12-18 | Refactor (#234): a model tool that adds one step from a panel derives from `ModelOperationMode` |
| 18 | 2026-12-18 | Refactor (#235): a command of a step takes its helpers from `command_support.h` |
| 19 | 2026-12-18 | As built (#42), from Hole: a step of its own in `eval/model_holes.cpp`, a check shown in amber, `add_step()` and `edit_step()` of `shape_commands.h` for the commands of a step with formulas |
| 20 | 2026-12-30 | Refactor (#407): the picture tables are in files of their own by area; the lists in `walks/all.h` and `examples/all.h` have one entry per line |
| 21 | 2027-01-01 | As built (#140): a tool has an entry in `tool_guide.cpp` |
