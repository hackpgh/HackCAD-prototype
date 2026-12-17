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
(p4). The repository's `vcpkg.json` lists Open CASCADE, Eigen, GoogleTest and Qt so far. Each has a written
evaluation in `docs/dependencies.md` on `main`.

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

Today the core's tests use GoogleTest and the window's test uses Qt Test; the other kinds are still to come.

## Continuous integration

[Automatic builds](../architecture/ci.md) describes what exists: builds and tests on three systems, memory checks, and
reports of coverage and missing comments. The rest of this section is the plan.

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

You need CMake 3.21 or newer, a C++20 compiler, Python 3.9 or newer (for the checks of the build) and either
vcpkg or the libraries themselves.

```sh
cmake -S . -B build && cmake --build build
ctest --test-dir build
```

With `VCPKG_ROOT` set, the first run builds the libraries, which can take a long time; after that vcpkg takes
them from its cache. [Build and libraries](../architecture/build.md) has the presets, the options and what to do
when a library is missing.

**clang-tidy** is a tool of the developer and is linked into nothing. On a Mac, `brew install llvm` provides it; Homebrew keeps it off the PATH,
so add `$(brew --prefix llvm)/bin` to it in `~/.zshrc` and open a new terminal (the commands are on the [home page](../index.md)). The build
keeps Apple's compiler either way. The lint test of issue #185 uses it and is skipped without it.
