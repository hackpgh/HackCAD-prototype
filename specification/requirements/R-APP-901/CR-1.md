---
id: R-APP-901.CR-1
target: R-APP-901
kind: revision
version: 0.3.1
date: 2026-12-14
issue: 1
summary: "as built (#1): an installed Qt is used before vcpkg's, oldest accepted versions, choice kept per build folder, fuller messages"
from: e80bfbec43b0
to: 141b32d48a2c
---

## Clauses

@ C7 edit
~ A-BLD-1 MUST stop configuring, when a required library is not [-found,-]{+found or is too old,+} with [-a-]{+one+} message that names {+every such library, +}the [-library-]{+oldest version accepted+} and the preset command to use instead
@ C9 insert after C8
+ A-BLD-1 MUST use a Qt found through `CMAKE_PREFIX_PATH` or `Qt6_DIR` instead of building `qtbase` with vcpkg, unless `HACKCAD_QT` is `vcpkg`
@ C10 insert after C9
+ A-BLD-1 MUST accept installed libraries from these versions on: Open CASCADE 8.0, Eigen 5.0, Qt 6.8 and GoogleTest 1.15
@ C11 insert after C10
+ A-BLD-1 MUST choose the source of the libraries and of Qt once per build folder and keep it when the folder is built again
@ C12 insert after C11
+ A-BLD-1 MUST stop configuring a preset, when `VCPKG_ROOT` is not set, with a message that says how to set it

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,2 +8,2 @@
 **When** the project is configured with `-DHACKCAD_BUILD_SHELL=OFF`, built and tested.
-**Then** the build and the GoogleTest core tests pass, no target named `HackCAD` exists, and listing the symbols of the `hackcad_core` library shows none that start with `Qt` or `_ZN1Q`.
+**Then** the build and the GoogleTest core tests pass, no target named `HackCAD` exists, and listing the symbols of the `hackcad_core` library shows no Qt class or function, while the same check on the shell library of a full build does find some.
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-**Given** a try-compile test (run by ctest) with one source file that links `hackcad_core` and includes `core/document.h`, and a second one that includes `TopoDS_Shape.hxx`.
+**Given** a try-compile test (run by ctest) with one source file that links `hackcad_core` and includes the private header `core/title.h`, and a second one that includes `TopoDS_Shape.hxx`.
 **When** each file is compiled with the shell's include paths.
--- a/TC-4.md
+++ b/TC-4.md
@@ -3,3 +3,3 @@
 title: The plain commands build, or say what is missing
-verifies: [C6, C7]
+verifies: [C6, C7, C9, C10, C11, C12]
 ---
@@ -9 +9,3 @@
 **Then** the first two build `HackCAD` and the test programs; the third stops while configuring, and its output contains `Open CASCADE` and `cmake --preset`.
+
+**And** with a Qt in `CMAKE_PREFIX_PATH`, vcpkg is not asked for `qtbase`, unless `HACKCAD_QT` is `vcpkg`; a folder configured with vcpkg keeps using it when `VCPKG_ROOT` is no longer set; an installed library older than C10 allows is reported with the version found; and a preset without `VCPKG_ROOT` stops with a message that contains `VCPKG_ROOT`.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** One set of CMake files builds HackCAD on macOS, Linux and Windows. Libraries come from a vcpkg manifest with one pinned baseline. Three presets exist from the start: `mac-arm64`, `linux-x64` and `win-x64`; each uses the Ninja generator and a vcpkg triplet that builds shared libraries (`arm64-osx-dynamic`, `x64-linux-dynamic`, `x64-windows`). The build makes a core library, `hackcad_core`, that knows nothing of Qt, and the app `HackCAD` that links it. Anything that needs Qt sits behind the option `HACKCAD_BUILD_SHELL` (on by default), so the core can be built on its own. The project template's plain commands keep working: if `VCPKG_ROOT` is set, the build uses vcpkg by itself; if not, it uses the libraries installed on the machine; and if one is missing, it stops and says which, and which preset to use instead.
+**Requirement.** One set of CMake files builds HackCAD on macOS, Linux and Windows. Libraries come from a vcpkg manifest with one pinned baseline. Three presets exist from the start: `mac-arm64`, `linux-x64` and `win-x64`; each uses the Ninja generator and a vcpkg triplet that builds shared libraries (`arm64-osx-dynamic`, `x64-linux-dynamic`, `x64-windows`). The build makes a core library, `hackcad_core`, that knows nothing of Qt, and the app `HackCAD` that links it. Anything that needs Qt sits behind the option `HACKCAD_BUILD_SHELL` (on by default), so the core can be built on its own. The project template's plain commands keep working: if `VCPKG_ROOT` is set, the build uses vcpkg by itself; if not, it uses the libraries installed on the machine; and if one is missing or too old, it stops and says which, and which preset to use instead.
 
-**Rationale.** Every machine then builds the same library versions, and the split between core and shell is enforced by the build rather than by habit (SRC-17#p7). The dynamic triplets matter because vcpkg links statically by default on macOS and Linux, which would break the LGPL rule in ADR-5. The generator, option and triplet names are assumed; the sources only fix the presets, the manifest and the split.
+Qt is the exception to the pinned versions: building it takes long and many developers have it already, so a Qt that CMake can find is used, and vcpkg builds the pinned one only when there is none. In the manifest, Qt is in the feature `shell` and GoogleTest in the feature `tests`. The choice is kept per build folder, so building again from a terminal without `VCPKG_ROOT` does not switch libraries halfway.
+
+**Rationale.** Every machine then builds the same library versions, and the split between core and shell is enforced by the build rather than by habit (SRC-17#p7). The dynamic triplets matter because vcpkg links statically by default on macOS and Linux, which would break the LGPL rule in ADR-5. The generator, option and triplet names are assumed; the sources only fix the presets, the manifest and the split. The oldest versions accepted are assumed too: the major version that is pinned, and for Qt the long-term version before it.
 
```
