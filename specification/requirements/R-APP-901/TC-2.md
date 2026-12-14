---
id: TC-2
title: The core builds and tests without Qt
verifies: [C3, C4]
---

**Given** a Linux container with no Qt installed and the manifest's shell feature turned off.
**When** the project is configured with `-DHACKCAD_BUILD_SHELL=OFF`, built and tested.
**Then** the build and the GoogleTest core tests pass, no target named `HackCAD` exists, and listing the symbols of the `hackcad_core` library shows no Qt class or function, while the same check on the shell library of a full build does find some.
