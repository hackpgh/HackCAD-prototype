---
id: TC-3
title: The shell cannot reach private core headers
verifies: [C5]
---

**Given** a try-compile test (run by ctest) with one source file that links `hackcad_core` and includes the private header `core/title.h`, and a second one that includes `TopoDS_Shape.hxx`.
**When** each file is compiled with the shell's include paths.
**Then** both fail with "file not found", and a third file that includes `hackcad/hc_api.h` compiles.
