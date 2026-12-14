# Architecture

These pages describe the code as it is today. The plan for the finished app is in the specification: its [components](../../specification/architecture/elements.md), [data model](../../specification/architecture/model.md) and [technical decisions](../../specification/architecture/decisions.md).

## What exists today

The build, a first piece of geometry and very little app. The program opens a window of 640 × 400 pixels that shows the word "HackCAD". Behind the C interface, the core can extrude a block and give its mesh; no window shows it yet.

| Path on `main` | What it is |
|---|---|
| `include/hackcad/hc_api.h` | The C interface, the only header the app may include. It makes a document, runs a command, gives a mesh and the app's name. |
| `src/core/` | The library `hackcad_core`. It does not use Qt. [Kernel adapter and C interface](kernel.md) explains its files. |
| `src/shell/` | The library `hackcad_shell` (`StartWindow`, a Qt Widgets window) and the app `HackCAD` (`main.cpp`), which only opens it. |
| `tests/core/`, `tests/shell/`, `tests/buildsystem/` | Tests of the core (GoogleTest), of the windows (Qt Test) and of the build itself (Python). |
| `CMakeLists.txt`, `cmake/`, `CMakePresets.json`, `vcpkg.json` | The build description and the list of libraries. |
| `.github/`, `tools/ci/` | The [automatic builds](ci.md) of every push. |
| `docs/dependencies.md`, `tools/check_dependencies.py` | Why each library was accepted, and the check that keeps that record complete. |

```mermaid
flowchart LR
  app["HackCAD<br/><small>main()</small>"] --> shell["hackcad_shell<br/><small>Qt windows</small>"]
  shell -->|hc_api.h only| core["hackcad_core<br/><small>no Qt</small>"]
  core --> adapter["hackcad_kernel<br/><small>the kernel adapter, inside the core</small>"]
  adapter --> kernel["Open CASCADE"]
  core --> eigen["Eigen"]
  coretests["core_tests<br/><small>GoogleTest</small>"] --> core
  shelltests["start_window_test<br/><small>Qt Test</small>"] --> shell
```

[Build and libraries](build.md) explains how the parts are built, where the libraries come from, and how tests are registered.

## How this differs from the target

| Today | Target in the specification |
|---|---|
| The C interface has one command and gives meshes | All commands, events and queries, with published schemas (A-API-1) |
| The kernel adapter makes boxes, extrudes, joins, cuts, intersects, measures and meshes | Also revolve, fillet, shell, STEP and the history of faces (A-KERN-1) |
| The document is a list of blocks, without undo | The document store with its command log (A-DOC-1) |
| Only the tests use Eigen | The sketch solver (A-SOLV-1) |
| No sketching or 3D view | The components listed in the specification |

Stage S0 of the [implementation plan](../../definition/implementation-plan.md) makes these changes first. Built so far: the build system, the [automatic builds](ci.md) and the [kernel adapter](kernel.md).

## How these pages grow

When a module is built, it gets its own page here: what it is for, the A- and R- items it realizes, how data moves through it, its settings, and what is known to need work. Where the code and the specification differ, the specification is corrected in the same change, so the two stay in step.
