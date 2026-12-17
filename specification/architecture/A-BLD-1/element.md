---
id: A-BLD-1
title: Build, CI and packaging
status: active
version: 0.10.28
rev: 1
page: ARCH.1
slot: elements
order: 26
level: component
realizes: [F-APP-5]
hash: 5e6446e2ca47
refs: [A-UI-1]
---

P1: provides: CMake targets `hackcad_core`, `hackcad_render` and `HackCAD`, and their test programs
P2: provides: presets `mac-arm64`, `linux-x64` and `win-x64`, and the smoke presets `ios-arm64` and `wasm`
P3: provides: vcpkg manifest with a pinned baseline, and the record of why each library was accepted
P4: provides: CI workflow — build, tests, sanitizers, screenshots, benchmarks and reports
P5: provides: release packages with licence texts, per operating system
P6: provides: portability checks run by `ctest` on every machine that has the tools — `lint` (clang-tidy over `src/`: a variable read after a move, a standard name used without its header), `build.portable_names` (names that POSIX or Windows define), `build.warnings` (a small file for each kind of warning that must fail) and a compile of every header alone; the Mac build also includes the system headers Linux brings in by itself, so that a mistake found only on Linux or Windows fails there too
U1: uses A-UI-1 — the app that is built and packaged
K1: `hackcad_core` MUST build and pass its tests without Qt and without a display
K2: Every library MUST be pinned, and MUST be added only with a recorded evaluation
K3: LGPL libraries MUST be shipped as shared libraries on the desktop, and GPL code MUST NOT be linked
K4: The code MUST compile without warnings on Clang, with no compiler extensions, and use `std::filesystem` for paths
K5: `cmake -S . -B build && cmake --build build` and `ctest --test-dir build` MUST keep working
