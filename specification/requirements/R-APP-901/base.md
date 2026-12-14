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
<!-- file: TC-1.md -->
---
id: TC-1
title: Each preset builds from a clean checkout
verifies: [C1, C2, C8]
---

**Given** a clean checkout on a macOS arm64, a Linux x64 and a Windows x64 runner with vcpkg installed.
**When** `cmake --preset <name>`, `cmake --build --preset <name>` and `ctest --preset <name>` run with the preset of that system.
**Then** all three commands exit with 0, the CMake cache shows the triplet `arm64-osx-dynamic`, `x64-linux-dynamic` or `x64-windows`, and a Python check finds exactly one `builtin-baseline` of 40 hex digits in `vcpkg.json` and no `find_package` library missing from it.
<!-- file: TC-2.md -->
---
id: TC-2
title: The core builds and tests without Qt
verifies: [C3, C4]
---

**Given** a Linux container with no Qt installed and the manifest's shell feature turned off.
**When** the project is configured with `-DHACKCAD_BUILD_SHELL=OFF`, built and tested.
**Then** the build and the GoogleTest core tests pass, no target named `HackCAD` exists, and listing the symbols of the `hackcad_core` library shows none that start with `Qt` or `_ZN1Q`.
<!-- file: TC-3.md -->
---
id: TC-3
title: The shell cannot reach private core headers
verifies: [C5]
---

**Given** a try-compile test (run by ctest) with one source file that links `hackcad_core` and includes `core/document.h`, and a second one that includes `TopoDS_Shape.hxx`.
**When** each file is compiled with the shell's include paths.
**Then** both fail with "file not found", and a third file that includes `hackcad/hc_api.h` compiles.
<!-- file: TC-4.md -->
---
id: TC-4
title: The plain commands build, or say what is missing
verifies: [C6, C7]
---

**Given** one machine with `VCPKG_ROOT` set, one with the libraries installed by the system's package manager and `VCPKG_ROOT` unset, and one with `VCPKG_ROOT` unset and Open CASCADE absent.
**When** `cmake -S . -B build && cmake --build build` runs on each.
**Then** the first two build `HackCAD` and the test programs; the third stops while configuring, and its output contains `Open CASCADE` and `cmake --preset`.
<!-- file: prose.md -->
**Requirement.** One set of CMake files builds HackCAD on macOS, Linux and Windows. Libraries come from a vcpkg manifest with one pinned baseline. Three presets exist from the start: `mac-arm64`, `linux-x64` and `win-x64`; each uses the Ninja generator and a vcpkg triplet that builds shared libraries (`arm64-osx-dynamic`, `x64-linux-dynamic`, `x64-windows`). The build makes a core library, `hackcad_core`, that knows nothing of Qt, and the app `HackCAD` that links it. Anything that needs Qt sits behind the option `HACKCAD_BUILD_SHELL` (on by default), so the core can be built on its own. The project template's plain commands keep working: if `VCPKG_ROOT` is set, the build uses vcpkg by itself; if not, it uses the libraries installed on the machine; and if one is missing, it stops and says which, and which preset to use instead.

**Rationale.** Every machine then builds the same library versions, and the split between core and shell is enforced by the build rather than by habit (SRC-17#p7). The dynamic triplets matter because vcpkg links statically by default on macOS and Linux, which would break the LGPL rule in ADR-5. The generator, option and triplet names are assumed; the sources only fix the presets, the manifest and the split.

**Verification.** CI configures and builds each preset from a clean checkout, builds the core without Qt, and checks that the core library has no Qt symbol in it. A run with a library missing shows the message.
