---
id: TC-2
title: A slower solver fails CI
verifies: [C2]
---

Framework: Python unittest, as the build test `build.benchmarks`.

**Given** a baseline file with a median of 8.0 ms.

**When** the comparison script reads a run with a median of 8.9 ms, and then one with 8.7 ms.

**Then** the first exits with an error naming the benchmark and +11%; the second passes.
