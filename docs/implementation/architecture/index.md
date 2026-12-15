# Architecture

These pages describe the code as it is today. The plan for the finished app is in the specification: its [components](../../specification/architecture/elements.md), [data model](../../specification/architecture/model.md) and [technical decisions](../../specification/architecture/decisions.md).

## What exists today

The build, a document that changes by commands, a first piece of geometry, a 3D view and the window around it. The program begins with a start screen that asks what to make and lists the last projects. A project opens in the [window](window.md) with its workspaces, where the [3D view](viewport.md), the model tree, the timeline and the status bar work and the other regions wait for their tools. Projects can be saved, and nothing unsaved closes without a question. After a crash the app offers to restore the work. It is drawn in Qt's Fusion style, light or dark as the system is. Behind the C interface, the core keeps parts with extruded blocks, undoes any number of changes, saves them in `.hackcad` files and gives meshes, which the view shows. The tool Sketch puts a [sketch](sketches.md) on a plane or a face, in a first part if there is none, and its [tools draw](sketch-drawing.md) lines, arcs, circles, rectangles, slots, polygons, ellipses and splines there, and [change them](sketch-editing.md) by rounding, offsetting, trimming and mirroring. Nothing makes a body yet, so a new project shows the empty origin planes.

| Path on `main` | What it is |
|---|---|
| `include/hackcad/hc_api.h` | The C interface, the only header the app may include. It opens and saves a document, runs commands, undoes them, gives events and meshes, reads project types, answers read-only queries (`hc_query`), and shows and reads lengths. |
| `include/hackcad/hc_schema.json` | The schema of all commands and events, and of project types. |
| `data/` | The four [project types](units-and-types.md) and the tool sets, built into the core. |
| `src/core/` | The library `hackcad_core`. It does not use Qt. [Document store and C interface](document.md), [Project files and recovery](files.md), [Units and project types](units-and-types.md), [Kernel adapter](kernel.md), [Sketch solver](sketch-solver.md), [Drawing in a sketch](sketch-drawing.md), [Changing a sketch](sketch-editing.md) and [Sketches on planes and faces](sketches.md) explain its files. |
| `src/render/` | The libraries `hackcad_scene` and `hackcad_renderer`: what the [3D view](viewport.md) shows, and drawing it. |
| `src/shell/` | The library `hackcad_shell` with the [window and everything in it](window.md), the [3D view](viewport.md), the [settings and the length field](units-and-types.md), and the [theme](screens.md), and the app `HackCAD` (`main.cpp`), which only opens it. |
| `tests/core/`, `tests/render/`, `tests/shell/`, `tests/buildsystem/` | Tests of the core (GoogleTest), of the windows (Qt Test) and of the build itself (Python). |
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
  shelltests["start_window_test, edit_menu_test,<br/>value_field_test, delete_parameter_test,<br/>recovery_test, length_field_test,<br/>member_profile_test, type_change_test,<br/>command_search_test,<br/>settings_test, screens_test,<br/>project_files_test, start_screen_test,<br/>workspaces_test, tool_bar_test,<br/>status_bar_test,<br/>viewport_render_test,<br/>viewport_camera_test, viewport_pick_test,<br/>viewport_window_test, viewport_sketch_test,<br/>viewport_drawing_test,<br/>acceptance_test, acceptance_harness_test<br/><small>Qt Test</small>"] --> shell
```

[Build and libraries](build.md) explains how the parts are built, where the libraries come from, and how tests are registered.

## How this differs from the target

| Today | Target in the specification |
|---|---|
| The C interface has 19 commands, one event type, a published schema, the `project`, `outline`, `parameters`, `expression`, `sketch`, `sketch_shape`, `sketch_state` and `sketch_face` views of `hc_query`, meshes, project types and lengths | Also the other views of `hc_query`, import and export, and the commands of every module (A-API-1) |
| The kernel adapter makes boxes, extrudes, joins, cuts, intersects, measures and meshes | Also revolve, fillet, shell, STEP and the history of faces (A-KERN-1) |
| The document holds its type, its units, parameters, parts, sketches and extruded blocks, with log, undo and events | Also the graph of references (A-DOC-1) |
| A `.hackcad` file holds the manifest and the document | Also library parts, drawings, a thumbnail and the shape cache (A-FILE-1) |
| The window has its regions and a command search; most tools, the library, the properties and the hints are shown without a function | All of them working (A-UI-1) |
| The 3D view shows bodies, shaded with edges, and the sketch that is open | Also finished sketches, previews, toolpaths and display modes (A-REND-1) |
| A sketch can be placed, opened, drawn and solved | The other tools, rules and dimensions (issues 16 to 24) |

Stage S0 of the [implementation plan](../../definition/implementation-plan.md) makes these changes first. Built so far: the build system, the [automatic builds](ci.md) with the [smoke builds for iPadOS and WebAssembly](smoke-builds.md), the [kernel adapter](kernel.md), the [document store](document.md), [project files and recovery](files.md), [units and project types](units-and-types.md), [parameters and formulas](parameters.md), [sketches on planes and faces](sketches.md), [drawing in them](sketch-drawing.md) and [changing what is drawn](sketch-editing.md), the [3D view](viewport.md), the [window](window.md) the [check of screens against their mockups](screens.md) and the [tutorial steps as tests](acceptance.md), of which step 1 of S2, S7 and S8 exists.

## How these pages grow

When a module is built, it gets its own page here: what it is for, the A- and R- items it realizes, how data moves through it, its settings, and what is known to need work. Where the code and the specification differ, the specification is corrected in the same change, so the two stay in step.
