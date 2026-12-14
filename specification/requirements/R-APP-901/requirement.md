---
id: R-APP-901
title: One build description with pinned libraries
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 901
source: [ADR-2, SRC-17#p4, SRC-17#p7, SRC-15#p44]
constrained_by: [A-BLD-1, A-UI-1]
hash: e80bfbec43b0
---

C1: A-BLD-1 MUST provide `CMakePresets.json` with configure, build and test presets named `mac-arm64`, `linux-x64` and `win-x64`
C2: A-BLD-1 MUST declare every third-party library in `vcpkg.json` with one `builtin-baseline` commit
C3: A-BLD-1 MUST build `hackcad_core` as a C++20 library that neither includes nor links Qt
C4: A-BLD-1 MUST configure and build the core and its tests on a machine without Qt when `HACKCAD_BUILD_SHELL` is `OFF`
C5: A-BLD-1 MUST expose only the folder `include/` of `hackcad_core` to A-UI-1, so that including a private core header or a kernel header from shell code fails to compile
C6: A-BLD-1 MUST build the app and the tests with `cmake -S . -B build && cmake --build build`: through vcpkg with the shared-library triplet when `VCPKG_ROOT` is set, otherwise with the libraries installed on the machine
C7: A-BLD-1 MUST stop configuring, when a required library is not found, with a message that names the library and the preset command to use instead
C8: A-BLD-1 MUST set the vcpkg triplets `arm64-osx-dynamic`, `x64-linux-dynamic` and `x64-windows` in the presets `mac-arm64`, `linux-x64` and `win-x64`
V1: A clean checkout builds with each preset and with the plain commands; a core that uses Qt, or a shell that includes a private core header, does not build
