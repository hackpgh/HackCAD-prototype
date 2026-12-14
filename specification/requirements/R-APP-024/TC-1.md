---
id: TC-1
title: Trend in CI
verifies: [C1, C2, C3, C5]
---

Benchmark program in CI on fixed runners.

**Given** stored results of the last accepted build.
**When** start-up, orbiting 500,000 and 2,000,000 triangles, and opening the S8 project are each measured five times.
**Then** each median is at most 10 % worse than the stored one, or the build fails.
