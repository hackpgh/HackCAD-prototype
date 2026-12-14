---
id: TC-7
title: Same answer without a GPU
verifies: [C9, C10]
---

**Runner.** GoogleTest (core)

**Given** the jobs of TC-1 to TC-6.

**When** they are simulated with the GPU and without it, at 1x and at 50x.

**Then** the lists of findings are equal.
