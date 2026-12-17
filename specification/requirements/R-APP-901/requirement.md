---
id: R-APP-901
title: One build description with pinned libraries
status: active
version: 0.3.1
rev: 1
page: REQ.APP
slot: reqs
order: 901
source: [ADR-2, SRC-17#p4, SRC-17#p7, SRC-15#p44]
constrained_by: [A-BLD-1, A-UI-1]
hash: 141b32d48a2c
refs: [A-BLD-1, A-UI-1]
pins: [specification@0.10.15]
---

C1: A-BLD-1 MUST provide `CMakePresets.json` with configure, build and test presets named `mac-arm64`, `linux-x64` and `win-x64`
C2: A-BLD-1 MUST declare every third-party library in `vcpkg.json` with one `builtin-baseline` commit
C3: A-BLD-1 MUST build `hackcad_core` as a C++20 library that neither includes nor links Qt
C4: A-BLD-1 MUST configure and build the core and its tests on a machine without Qt when `HACKCAD_BUILD_SHELL` is `OFF`
C5: A-BLD-1 MUST expose only the folder `include/` of `hackcad_core` to A-UI-1, so that including a private core header or a kernel header from shell code fails to compile
C6: A-BLD-1 MUST build the app and the tests with `cmake -S . -B build && cmake --build build`: through vcpkg with the shared-library triplet when `VCPKG_ROOT` is set, otherwise with the libraries installed on the machine
C7: A-BLD-1 MUST stop configuring, when a required library is not found or is too old, with one message that names every such library, the oldest version accepted and the preset command to use instead
C8: A-BLD-1 MUST set the vcpkg triplets `arm64-osx-dynamic`, `x64-linux-dynamic` and `x64-windows` in the presets `mac-arm64`, `linux-x64` and `win-x64`
C9: A-BLD-1 MUST use a Qt found through `CMAKE_PREFIX_PATH` or `Qt6_DIR` instead of building `qtbase` with vcpkg, unless `HACKCAD_QT` is `vcpkg`
C10: A-BLD-1 MUST accept installed libraries from these versions on: Open CASCADE 8.0, Eigen 5.0, Qt 6.8 and GoogleTest 1.15
C11: A-BLD-1 MUST choose the source of the libraries and of Qt once per build folder and keep it when the folder is built again
C12: A-BLD-1 MUST stop configuring a preset, when `VCPKG_ROOT` is not set, with a message that says how to set it
V1: A clean checkout builds with each preset and with the plain commands; a core that uses Qt, or a shell that includes a private core header, does not build
