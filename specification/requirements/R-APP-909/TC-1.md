---
id: TC-1
title: The comparison applies both limits
verifies: [C2, C3, C4]
---

Framework: Python unittest, as the build test `build.benchmarks`.

**Given** result files with `sketch_drag_200` at 10.0 ms before, and after at 10.9 ms, at 11.2 ms, and at 17 ms with a budget of 16 ms; and a case that exists only after, at 50 ms with a budget of 100 ms.
**When** `tools/benchmarks.py compare` compares them with a limit of 10%.
**Then** 10.9 passes, 11.2 fails with `+12%`, 17 fails as over its budget, and the last case is listed as new and passes. Run through `measure()` with stand-in programs, a case slower in the first run only passes, one slower in both fails with both changes, one over its budget in both fails, the second run is made only when the first fails, and a program the old version lacks makes its cases new.
