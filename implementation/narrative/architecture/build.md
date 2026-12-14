---
title: Build and libraries
---

# Build and libraries

How HackCAD is built, where its libraries come from and how its tests are registered. It realizes A-BLD-1 and
part of A-TEST-1, and implements R-APP-901, R-APP-902 and R-APP-903.

## From a command to a build

```mermaid
flowchart TD
  start["cmake -S . -B build<br/>or cmake --preset name"] --> root{"VCPKG_ROOT set?"}
  root -->|yes| qt{"Qt 6 in CMAKE_PREFIX_PATH?"}
  root -->|"no, plain command"| machine["Installed libraries"]
  root -->|"no, preset"| stop1["Stops: set VCPKG_ROOT"]
  qt -->|yes| own["vcpkg builds everything but Qt"]
  qt -->|no| all["vcpkg builds everything"]
  machine --> check{"All found and new enough?"}
  own --> check
  all --> check
  check -->|no| stop2["Stops: names each missing library<br/>and the preset to use"]
  check -->|yes| build["hackcad_core, then the app and the tests"]
```

| File | What it does |
|---|---|
| `vcpkg.json` | The libraries and the one vcpkg commit (`builtin-baseline`) that fixes their versions. The feature `shell` holds Qt, `tests` holds GoogleTest. |
| `CMakePresets.json` | `mac-arm64`, `linux-x64` and `win-x64`: Ninja, shared libraries, build folder `build/<preset>`. Each shows only on its own system. |
| `cmake/HackCADLibrarySource.cmake` | Runs before `project()`. Picks vcpkg or the installed libraries, the triplet, and where Qt comes from. |
| `cmake/HackCADLibraries.cmake` | Finds the libraries and reports all missing ones in one message. |
| `cmake/HackCADWarnings.cmake` | Warnings for our own code, as errors. |
| `cmake/HackCADTests.cmake` | The functions that register tests with their label. |

## Options

| Option | Default | Meaning |
|---|---|---|
| `HACKCAD_BUILD_SHELL` | `ON` | `OFF` builds the core and its tests without looking for Qt. |
| `HACKCAD_LIBRARIES` | `auto` | `vcpkg` or `system` to decide regardless of `VCPKG_ROOT`. The presets set `vcpkg`. |
| `HACKCAD_QT` | `auto` | With vcpkg: `installed` uses the Qt on the computer, `vcpkg` builds the pinned one. |
| `HACKCAD_WARNINGS_AS_ERRORS` | `ON` | `OFF` lets a compiler with new warnings finish. |
| `BUILD_TESTING` | `ON` | `OFF` leaves out the tests and GoogleTest. |

The source of the libraries and of Qt is chosen once per build folder. To change it, delete the folder or add
`--fresh`.

## Versions

| Library | Pinned | Oldest accepted when installed |
|---|---|---|
| Open CASCADE | 8.0.1 | 8.0 |
| Eigen | 5.0.1 | 5.0 |
| Qt | 6.12.1 | 6.8 |
| GoogleTest | 1.18.0 | 1.15 |

An installed Qt is not pinned: its version is whatever the computer has. On 14 December 2026 Homebrew's Open CASCADE
was 7.9.3, too old, so on a Mac the plain commands need `VCPKG_ROOT`.

## What keeps the core and the app apart

`hackcad_core` is a static library that publishes only the folder `include/`. Open CASCADE and Eigen are linked
`PRIVATE`, so their headers do not reach the app either, and stay shared libraries of their own. `hackcad_shell`
publishes `src/shell/`, not `src/`, for the same reason: with `src/` on the include path, `core/title.h` would
compile in shell code.

## Tests

`ctest --test-dir build` runs everything; `-L <label>` picks a group.

| Label | Tests | Registered with |
|---|---|---|
| `core` | One per GoogleTest case in `tests/core/`, for example `title.names_the_app` | `hackcad_add_core_tests(<program>)` |
| `shell` | One per Qt Test program in `tests/shell/`, run without a display | `hackcad_add_shell_test(<program>)` |
| `build` | Python checks of the build itself, and `dependency_record` | `hackcad_add_build_test(<name> <script>)` |

| Build check | What would make it fail |
|---|---|
| `build.manifest` | A library the build looks for that is not in `vcpkg.json`; a second baseline; a preset with the wrong triplet |
| `build.configure` | The wrong source or triplet; a missing library that is not named. Uses a stand-in for vcpkg, so it downloads nothing |
| `build.no_qt_in_core` | A Qt symbol in the core, or Qt loaded by its test program. It also checks that it does find Qt in the shell |
| `build.shell_isolation` | Shell code that can include `core/title.h` or `TopoDS_Shape.hxx` |
| `build.labels` | A test without exactly one label |
| `build.failing_test_fails` | A failing GoogleTest case that does not fail the `ctest` command |
| `build.dependency_check`, `dependency_record` | A library without a complete entry in `docs/dependencies.md`, a licence that is not allowed, a static LGPL library |

## Adding a library

1. Write its entry in `docs/dependencies.md` on `main`.
2. Add it to `vcpkg.json`.
3. Add a `hackcad_find(...)` line in `cmake/HackCADLibraries.cmake`, and its name to `PACKAGES` in
   `tests/buildsystem/test_manifest.py`.
4. Link it `PRIVATE` to the target that needs it.

## Known limits

- The Linux and Windows presets have been read by CMake but never built; automatic builds (R-APP-904) will do that.
  On Windows an installed Qt must also be on `PATH` when the tests run.
- Building Qt itself through vcpkg has not been tried; only its list of packages was resolved, for macOS and Linux.
- `dependency_record` reads the licences of the libraries named in the manifest, not of those they pull in.
- vcpkg's macOS and Linux triplets with shared libraries are community triplets: Microsoft does not test them with
  every library.
