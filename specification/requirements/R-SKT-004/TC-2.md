---
id: TC-2
title: A slower solver fails CI
verifies: [C2]
---

Framework: Python unittest, as the build test `build.benchmarks`.

**Given** the results of the version before with a median of 8.0 ms.

**When** `tools/benchmarks.py compare` reads a run of the new version with a median of 8.9 ms, and then one with 8.7 ms.

**Then** the first exits with an error naming the benchmark and +11%; the second passes.
