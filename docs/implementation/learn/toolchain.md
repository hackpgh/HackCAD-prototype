---
title: Toolchain
---

# Toolchain

This page covers the tools used to build, test and document HackCAD. Items marked "planned" come from the
V1 Implementation Plan and the Feasibility Review; the final section describes what the repository does
today.

## CMake and presets

**CMake** is the build description: one set of `CMakeLists.txt` files that generates the native build
(Visual Studio, Xcode, Ninja or Make files) on each OS. The plan calls for one build description with CMake
presets per target: `win-x64`, `win-arm64`, `mac-arm64`, `ios-arm64`, `linux-x64` and `wasm`
(Feasibility review, p7).

## vcpkg manifests

**vcpkg** is a C++ package manager. In *manifest mode* a `vcpkg.json` file in the repository lists the
libraries, and a **pinned baseline** fixes which library versions are used, so every machine builds the
same ones (Feasibility review, p7). The roughly eight core libraries are all pinned this way
(p4). The current repository does not have a `vcpkg.json` yet; it gets one when the first non-Qt library is
added.

## Compilers per OS

**Build natively, do not cross-compile.** CI runs on Windows, macOS and Linux runners, and Apple targets
have to build on a Mac anyway. Only the web build is a true cross-compile, using Emscripten on Linux
(Feasibility review, p7). The documents name MSVC, Xcode and Emscripten as first-class targets for C++20
(p4, p7). To keep code portable the plan asks for Clang warnings on every platform, no compiler
extensions, and `std::filesystem` for paths (p8).

**Background.** In practice this means MSVC on Windows, Apple Clang on macOS, and GCC or Clang on Linux;
the documents do not pin versions.

## Tests

- **GoogleTest** for the engine, solver, core services and exporters. Every feature, solver and exporter
  is a stateless function with golden expectations (known-good numeric results such as volume, area,
  bounding box and face counts), and the same suite runs on every target; the WASM build runs under Node
  in CI (Design document, p58; Feasibility review, p8).
- **Qt Test** for the desktop UI and end-to-end acceptance scripts, with screenshot diffs against the
  tutorial images (Implementation plan, p1 and p7; Feasibility review, p11).
- **Property tests** for the sketch solver: randomised drags, degree-of-freedom counts.
- **Golden corpus** of 200+ models for persistent naming (Design document, p58).
- **C-interface contract tests**: every command and event checked against one shared schema, called
  in-process.
- **Coverage gate:** 85% line coverage on the engine and services (Implementation plan, p1).
- **Performance benchmarks** in CI; a regression over 10% fails the build.

The current prototype uses Qt Test only, for one core test (see below).

## Continuous integration

CI runs on all three operating systems for every change, because Windows hardware is only at the makerspace
(Feasibility review, p8, p11). The repository is in the HackPGH GitHub organization, so Windows builds run on
GitHub's hosted Windows runners, free for public repositories (p7). CI also packs the core into
`HackCADCore.xcframework` for the Apple slices and builds smoke targets for iPadOS and WASM so those never
rot. The plan also lists sanitizers, fuzzing of the C interface and clang-tidy in CI (Feasibility review,
p4, p10).

## Doc comments

Doc comments are required at file, class and function level: **Doxygen** for C++, **DocC** for Swift
and TSDoc for the web UI, and CI checks them (Implementation plan, p1; Design document, p59).
**Background.** Doxygen and DocC read specially formatted comments in the source and generate API
reference pages.

## Building the current repository

The repository today is a starting skeleton, built with CMake 3.21 or newer and a C++20 compiler. Its only
dependency is **Qt 6** (Widgets and Test modules), found with `find_package(Qt6 ...)`, so Qt 6 must be
installed and visible to CMake.

```sh
cmake -S . -B build && cmake --build build
ctest --test-dir build
```

What `CMakeLists.txt` defines:

| Target | Sources | Notes |
|---|---|---|
| `hackcad_core` | `src/core/title.cpp` | Static library with no Qt, tested on its own |
| `HackCAD` | `src/main.cpp` | The Qt Widgets application |
| `core_tests` | `tests/core_tests.cpp` | Qt Test executable, registered with CTest |

`CMAKE_AUTOMOC` is on so Qt's meta-object compiler runs automatically.
Keeping Qt out of `hackcad_core` mirrors the plan: the core must not depend on any shell.
