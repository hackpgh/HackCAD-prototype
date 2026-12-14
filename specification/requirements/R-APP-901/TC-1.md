---
id: TC-1
title: Each preset builds from a clean checkout
verifies: [C1, C2, C8]
---

**Given** a clean checkout on a macOS arm64, a Linux x64 and a Windows x64 runner with vcpkg installed.
**When** `cmake --preset <name>`, `cmake --build --preset <name>` and `ctest --preset <name>` run with the preset of that system.
**Then** all three commands exit with 0, the CMake cache shows the triplet `arm64-osx-dynamic`, `x64-linux-dynamic` or `x64-windows`, and a Python check finds exactly one `builtin-baseline` of 40 hex digits in `vcpkg.json` and no `find_package` library missing from it.
