---
id: A-BLD-1
title: Build, CI and packaging
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 26
level: component
realizes: [F-APP-5]
hash: 9e84440aae95
---

P1: provides: CMake targets `hackcad_core`, `hackcad_render` and `HackCAD`, and their test programs
P2: provides: presets `mac-arm64`, `linux-x64` and `win-x64`, and the smoke presets `ios-arm64` and `wasm`
P3: provides: vcpkg manifest with a pinned baseline, and the record of why each library was accepted
P4: provides: CI workflow — build, tests, sanitizers, screenshots, benchmarks and reports
P5: provides: release packages with licence texts, per operating system
U1: uses A-UI-1 — the app that is built and packaged
K1: `hackcad_core` MUST build and pass its tests without Qt and without a display
K2: Every library MUST be pinned, and MUST be added only with a recorded evaluation
K3: LGPL libraries MUST be shipped as shared libraries on the desktop, and GPL code MUST NOT be linked
K4: The code MUST compile without warnings on Clang, with no compiler extensions, and use `std::filesystem` for paths
K5: `cmake -S . -B build && cmake --build build` and `ctest --test-dir build` MUST keep working
<!-- file: prose.md -->
Builds, checks and packages HackCAD the same way on a laptop and in CI. CMake builds three things in order: the core library `hackcad_core`, which has no Qt; the renderer; and the Qt app. Libraries come from a vcpkg manifest with one pinned baseline, so every machine builds the same versions (SRC-17#p7).

There is one CMake preset per target: `mac-arm64`, `linux-x64` and `win-x64` from the start, with the iPadOS and WebAssembly builds of the core as smoke builds. Nothing is cross-compiled except WebAssembly; CI runs on macOS, Linux and Windows machines on every push, because development happens on macOS and Linux and Windows problems must show up early (SRC-17#p7-8).

The commands from the project template, `cmake -S . -B build && cmake --build build` and `ctest --test-dir build`, stay valid. Coverage and documentation comments are measured and reported but do not fail a build; that was decided in the plan. Releases 0.1 to 0.3 are unsigned CI builds, and signed installers come with 1.0.
