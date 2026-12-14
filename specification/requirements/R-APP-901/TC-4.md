---
id: TC-4
title: The plain commands build, or say what is missing
verifies: [C6, C7, C9, C10, C11, C12]
---

**Given** one machine with `VCPKG_ROOT` set, one with the libraries installed by the system's package manager and `VCPKG_ROOT` unset, and one with `VCPKG_ROOT` unset and Open CASCADE absent.
**When** `cmake -S . -B build && cmake --build build` runs on each.
**Then** the first two build `HackCAD` and the test programs; the third stops while configuring, and its output contains `Open CASCADE` and `cmake --preset`.

**And** with a Qt in `CMAKE_PREFIX_PATH`, vcpkg is not asked for `qtbase`, unless `HACKCAD_QT` is `vcpkg`; a folder configured with vcpkg keeps using it when `VCPKG_ROOT` is no longer set; an installed library older than C10 allows is reported with the version found; and a preset without `VCPKG_ROOT` stops with a message that contains `VCPKG_ROOT`.
