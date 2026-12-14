---
id: TC-4
title: The plain commands build, or say what is missing
verifies: [C6, C7]
---

**Given** one machine with `VCPKG_ROOT` set, one with the libraries installed by the system's package manager and `VCPKG_ROOT` unset, and one with `VCPKG_ROOT` unset and Open CASCADE absent.
**When** `cmake -S . -B build && cmake --build build` runs on each.
**Then** the first two build `HackCAD` and the test programs; the third stops while configuring, and its output contains `Open CASCADE` and `cmake --preset`.
