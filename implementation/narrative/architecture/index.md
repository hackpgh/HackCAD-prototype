# Architecture

These pages describe the code as it is today. The plan for the finished app is in the specification: its [components](../../specification/architecture/elements.md), [data model](../../specification/architecture/model.md) and [technical decisions](../../specification/architecture/decisions.md).

## What exists today

The build, and very little app. The program opens a window of 640 × 400 pixels that shows the word "HackCAD", and nothing else yet.

| Path on `main` | What it is |
|---|---|
| `include/hackcad/hc_api.h` | The C interface, the only header the app may include. One function so far: `hc_app_name()`. |
| `src/core/` | The library `hackcad_core`. It does not use Qt. `title.cpp` holds the name, `hc_api.cpp` passes it through the C interface. |
| `src/shell/` | The library `hackcad_shell` (`StartWindow`, a Qt Widgets window) and the app `HackCAD` (`main.cpp`), which only opens it. |
| `tests/core/`, `tests/shell/`, `tests/buildsystem/` | Tests of the core (GoogleTest), of the windows (Qt Test) and of the build itself (Python). |
| `CMakeLists.txt`, `cmake/`, `CMakePresets.json`, `vcpkg.json` | The build description and the list of libraries. |
| `.github/`, `tools/ci/` | The [automatic builds](ci.md) of every push. |
| `docs/dependencies.md`, `tools/check_dependencies.py` | Why each library was accepted, and the check that keeps that record complete. |

```mermaid
flowchart LR
  app["HackCAD<br/><small>main()</small>"] --> shell["hackcad_shell<br/><small>Qt windows</small>"]
  shell -->|hc_api.h only| core["hackcad_core<br/><small>no Qt</small>"]
  core --> kernel["Open CASCADE, Eigen<br/><small>private to the core</small>"]
  coretests["core_tests<br/><small>GoogleTest</small>"] --> core
  shelltests["start_window_test<br/><small>Qt Test</small>"] --> shell
```

[Build and libraries](build.md) explains how the parts are built, where the libraries come from, and how tests are registered.

## How this differs from the target

| Today | Target in the specification |
|---|---|
| The C interface gives only the app's name | Commands, events, queries and meshes (A-API-1) |
| The core links Open CASCADE and Eigen but only its tests use them | A kernel adapter that extrudes and tessellates (A-KERN-1) |
| Automatic builds pass on all three systems; a changed library baseline has not been tried | Every push is built and tested on macOS, Linux and Windows (R-APP-904) |
| No document, sketching, solids or 3D view | The components listed in the specification |

Stage S0 of the [implementation plan](../../definition/implementation-plan.md) makes these changes first; its first issue, the build system, is done.

## How these pages grow

When a module is built, it gets its own page here: what it is for, the A- and R- items it realizes, how data moves through it, its settings, and what is known to need work. Where the code and the specification differ, the specification is corrected in the same change, so the two stay in step.
