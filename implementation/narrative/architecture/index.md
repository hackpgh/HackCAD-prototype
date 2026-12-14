# Architecture

These pages describe the code as it is today. The plan for the finished app is in the specification: its [components](../../specification/architecture/elements.md), [data model](../../specification/architecture/model.md) and [technical decisions](../../specification/architecture/decisions.md).

## What exists today

Only the starting template. The program opens a window of 640 × 400 pixels that shows the word "HackCAD", and nothing else yet.

| Path on `main` | What it is |
|---|---|
| `src/core/title.h`, `src/core/title.cpp` | The library `hackcad_core`: one function, `core::title()`, that returns the app's name. It does not use Qt. |
| `src/main.cpp` | The app `HackCAD`: a Qt Widgets window with one label that shows the title. |
| `tests/core_tests.cpp` | One test, written with Qt Test, that checks the title. |
| `CMakeLists.txt` | Builds the library, the app and the test. It needs CMake 3.21, a C++20 compiler and an installed Qt 6 (Widgets and Test). |

```mermaid
flowchart LR
  app["HackCAD<br/><small>Qt app</small>"] --> core["hackcad_core<br/><small>no Qt</small>"]
  tests["core_tests<br/><small>Qt Test</small>"] --> core
```

Build and test:

```sh
cmake -S . -B build && cmake --build build
ctest --test-dir build
```

## How this differs from the target

The template already has the most important line in the right place: the core knows nothing of Qt. Everything else is still to come.

| Today | Target in the specification |
|---|---|
| The app includes the core's C++ header directly | The app reaches the core only through a C interface (A-API-1) |
| Qt comes from whatever is installed | All libraries are pinned in a vcpkg manifest, with one preset per system (R-APP-901) |
| Core tests use Qt Test | Core tests use GoogleTest; Qt Test is kept for the app (R-APP-902) |
| No automatic builds | Every push is built and tested on macOS, Linux and Windows (R-APP-904) |
| No document, sketching, solids or 3D view | The components listed in the specification |

Stage S0 of the [implementation plan](../../definition/implementation-plan.md) makes these changes first.

## How these pages grow

When a module is built, it gets its own page here: what it is for, the A- and R- items it realizes, how data moves through it, its settings, and what is known to need work. Where the code and the specification differ, the specification is corrected in the same change, so the two stay in step.
