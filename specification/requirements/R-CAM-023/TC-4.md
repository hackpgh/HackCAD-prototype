---
id: TC-4
title: Bad operations
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** copies of a clean job with: no tool, "needs a bit", an empty path, feed 0, feed NaN, plunge -100, and a clean, simulated job whose machine was given a lower maximum feed afterwards.

**When** each is posted.

**Then** each is refused, and the operation and what is wrong with it are named; the last one is refused because it changed after it was simulated, and after a new simulation no feed in the file is above the new maximum.
