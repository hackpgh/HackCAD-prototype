# Architecture

These pages describe the code as it is today. The plan for the finished app is in the specification: its [components](../../specification/architecture/elements.md), [data model](../../specification/architecture/model.md) and [technical decisions](../../specification/architecture/decisions.md).

## What exists today

The build, a document that changes by commands, a first piece of geometry, a 3D view and the window around it. The program begins with a start screen that asks what to make and lists the last projects. A project opens in the [window](window.md) with its workspaces, where the [3D view](viewport.md), the model tree, the timeline and the status bar work and the other regions wait for their tools. Projects can be saved, and nothing unsaved closes without a question. After a crash the app offers to restore the work. It is drawn in Qt's Fusion style, light or dark as the system is. Behind the C interface, the core keeps parts with extruded blocks, undoes any number of changes, saves them in `.hackcad` files and gives meshes, which the view shows. The tool Sketch puts a [sketch](sketches.md) on a plane or a face, in a first part if there is none, and its [tools draw](sketch-drawing.md) lines, arcs, circles, rectangles, slots, polygons, ellipses and splines there, and [change them](sketch-editing.md) by rounding, offsetting, trimming and mirroring. Edges of the parts can be [projected](projected-edges.md) into a sketch, one by one or all edges of a named feature, such as a part's holes, at once, and are followed there. The tool Extrude (E) makes a body from regions of a sketch, or joins, cuts or intersects one, and is called Push-pull while only flat faces are selected, when it moves those faces ([adding a feature](adding-a-feature.md) follows it). The tools Revolve, Sweep and Loft turn a profile about an axis, move it along a path, also over a curved face, or blend several profiles ([Extrude, Revolve, Sweep and Loft](model-tools.md)). The tools Hole, Fillet, Chamfer, Pattern, Mirror and Combine add [holes and threads](holes.md), [rounded or bevelled edges](rounds.md) and [copies](patterns.md), Shell and Draft [hollow a body and lean its faces](shells.md), Split [cuts a body in two with pins, dovetails or screw bosses, or makes a two-part enclosure](splits.md), Fit [sizes an opening for the part that goes in, makes a socket of its shape or test pieces to print](fits.md), and Measure [reads sizes](measure.md) without changing anything. While one of these tools is set, a ghost of its result is shown, from a [preview](rebuilding.md#previews) on a thread of the core. The [history bar](history.md) lists the steps of a part; it rolls them back, switches them off, moves them where what they need allows, renames and deletes them, and opens an earlier step in its tool again. The last row of every panel, [Only when](conditions.md), builds a feature only while a yes/no parameter has the chosen value. A new project shows the empty origin planes.

| Path on `main` | What it is |
|---|---|
| `include/hackcad/hc_api.h` | The C interface, the only header the app may include. It opens and saves a document, runs commands, undoes them, gives events and meshes, reads project types, answers read-only queries (`hc_query`), and shows and reads lengths. |
| `include/hackcad/hc_schema.json` | The schema of all commands and events, and of project types. |
| `data/` | The four [project types](units-and-types.md) and the tool sets, built into the core. |
| `src/core/` | The library `hackcad_core`. It does not use Qt. [Document store and C interface](document.md), [Project files and recovery](files.md), [Units and project types](units-and-types.md), [Kernel adapter](kernel.md), [Rebuilding the model](rebuilding.md), [Extrude, Revolve, Sweep and Loft](model-tools.md), [The history of a part](history.md), [Names of faces and edges](naming.md), [Parameters and formulas](parameters.md), [Sketch solver](sketch-solver.md), [Drawing in a sketch](sketch-drawing.md), [Changing a sketch](sketch-editing.md), [Projected edges](projected-edges.md), [Corners of a shape](corners.md), [Holes and threads](holes.md), [Fillets and chamfers](rounds.md), [Patterns, mirror and combine](patterns.md), [Shell and draft](shells.md), [Split and two-part enclosure](splits.md), [Fits and sockets](fits.md), [Conditions on features](conditions.md), [Measure](measure.md) and [Sketches on planes and faces](sketches.md) explain its files. |
| `src/render/` | The libraries `hackcad_scene` and `hackcad_renderer`: what the [3D view](viewport.md) shows, and drawing it. |
| `src/shell/` | The library `hackcad_shell` with the [window and everything in it](window.md), the [3D view](viewport.md), the [settings and the length field](units-and-types.md), the [theme](screens.md), the [tester reports](reports.md), and the app `HackCAD` (`main.cpp`), which only opens it. |
| `src/report/` | The library `hackcad_report`: builds the text of a tester report, without Qt ([Tester reports](reports.md)). |
| `tests/core/`, `tests/naming/`, `tests/render/`, `tests/report/`, `tests/shell/`, `tests/buildsystem/` | Tests of the core, the scene and the report (GoogleTest), of the windows (Qt Test) and of the build itself (Python). |
| `CMakeLists.txt`, `cmake/`, `CMakePresets.json`, `vcpkg.json` | The build description and the list of libraries. |
| `.github/`, `tools/ci/` | The [automatic builds](ci.md) of every push. |
| `tests/shell/screens/`, `tools/screen_clauses.py` | What of each screen is built, and the copy of its design that the tests compare it with: [Screens and mockups](screens.md). |
| `tests/acceptance/`, `tools/baselines.py` | The tutorial steps that run as tests in the window, and the accepted pictures of each: [Tutorial steps as tests](acceptance.md). |
| `docs/dependencies.md`, `tools/check_dependencies.py` | Why each library was accepted, and the check that keeps that record complete. |

```mermaid
flowchart LR
  app["HackCAD<br/><small>main()</small>"] --> shell["hackcad_shell<br/><small>Qt windows</small>"]
  shell -->|hc_api.h only| core["hackcad_core<br/><small>no Qt</small>"]
  shell --> renderer["hackcad_renderer<br/><small>no Qt</small>"]
  renderer --> scene["hackcad_scene<br/><small>no Qt, no Dawn</small>"]
  renderer --> dawn["Dawn"]
  core --> adapter["hackcad_kernel<br/><small>the kernel adapter, inside the core</small>"]
  adapter --> kernel["Open CASCADE"]
  core --> eigen["Eigen"]
  coretests["core_tests<br/><small>GoogleTest</small>"] --> core
  shelltests["the Qt Test programs of tests/shell<br/><small>Qt Test, listed on each page</small>"] --> shell
```

[Build and libraries](build.md) explains how the parts are built, where the libraries come from, and how tests are registered. [Adding a feature](adding-a-feature.md) says which files a new command, view, tool, type of step or mode touches.

## How this differs from the target

| Today | Target in the specification |
|---|---|
| The C interface has 64 commands, six types of events (the rebuild's five and `preview_ready`), a published schema, thirty-eight views of `hc_query` (the table on [Document store and C interface](document.md#reading-the-model-hc_query)), the previews (`hc_request_preview`, `hc_take_preview`, `hc_cancel_preview`), meshes, project types and lengths | Also the other views of `hc_query`, import and export, and the commands of every module (A-API-1) |
| The kernel adapter makes boxes, extrudes (both sides, with a start offset and a taper), revolves, sweeps and lofts, joins, cuts, intersects, pushes and pulls faces, rounds and bevels edges, drills holes, copies a body in a line, a grid, a circle or along a path and mirrors it, says where each face comes from, measures and meshes | Also shell, STEP, and fillets with more than one radius (A-KERN-1) |
| A thread of the core [rebuilds](rebuilding.md) the steps that changed (extrudes, push-pulls, revolves, sweeps, lofts, holes, fillets, chamfers, patterns, mirrors and combines), the ones that join, cut or intersect a body onto that body, keeps results in a cache and shows the last good model when one fails; a second thread computes the [ghost](rebuilding.md#previews) of a step that is being set | Also a cache in the project file (A-EVAL-1) |
| The document holds its type, its units, parameters, parts, sketches and the steps of every tool above, with log, undo and events | Also the graph of references (A-DOC-1) |
| Faces and edges have [names](naming.md) that last, and what a sketch has lost is repaired with a card | Also the references of every step (A-NAME-1) |
| A `.hackcad` file holds the manifest and the document | Also library parts, drawings, a thumbnail and the shape cache (A-FILE-1) |
| The window has its regions, a command search, a parameters panel, settings with an interface scale and a form for tester reports, the tool bar in [craft groups](window.md) with the common tools first, and the panels of the tools that exist; the other tools, the library, the properties and the hints are shown without a function | All of them working (A-UI-1) |
| The 3D view shows bodies, shaded with edges, the origin planes, a ground grid, the sketch that is open, a sketch selected in the model tree drawn where it lies, a switch that hides the bodies while a sketch is open, from below the top's features as ghosts, the ghost of a step that is being set, and the picks of Measure, with a view cube or an axis widget and a row of four icon buttons | Also finished sketches, toolpaths, display modes, lighter meshes and linked cameras (A-REND-1) |
| A sketch can be placed on a plane or a face, drawn, changed (fillet, offset, trim, extend, mirror, spline points), dragged and solved, with parameters in its sizes; its rules are listed in words, marked, added and removed; one [Dimension tool](dimensions.md) gives its sizes; the [corners of a closed shape](corners.md) are rounded, chamfered or left sharp in groups; and [a card](sketch-rules.md#when-a-rule-clashes) explains a rule that clashes and offers the ways out | Tools for text, which is shown and disabled; placing parts (A-SOLV-1) |

Stage S0 of the [implementation plan](../../definition/implementation-plan.md) makes these changes first. Built so far (the queued refactors, issues 169 to 174, change how some of these parts are joined, not what they do): the build system, the [automatic builds](ci.md) with the [smoke builds for iPadOS and WebAssembly](smoke-builds.md), the [kernel adapter](kernel.md), [rebuilding in the background](rebuilding.md) and [previews](rebuilding.md#previews), [the tools that make bodies from sketches](model-tools.md), [holes](holes.md), [rounds](rounds.md), [patterns](patterns.md), [shells and drafts](shells.md), [splits and enclosures](splits.md), [fits and sockets](fits.md), [conditions on features](conditions.md), [measuring](measure.md), [lasting names](naming.md), the [document store](document.md), [project files and recovery](files.md), [units and project types](units-and-types.md), [parameters and formulas](parameters.md), the [tester reports](reports.md), [sketches on planes and faces](sketches.md), [drawing in them](sketch-drawing.md) and [changing what is drawn](sketch-editing.md), the [3D view](viewport.md), the [window](window.md), the [check of screens against their mockups](screens.md) and the [tutorial steps as tests](acceptance.md), of which step 1 of S2, S7 and S8 exists.

## How these pages grow

When a module is built, it gets its own page here: what it is for, the A- and R- items it realizes, how data moves through it, its settings, and what is known to need work. Where the code and the specification differ, the specification is corrected in the same change, so the two stay in step.
