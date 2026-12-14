---
id: TC-4
title: Bad operations
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** copies of a clean job with: no tool, "needs a bit", an empty path, feed 0, feed NaN, plunge -100, and a feed within limits whose profile maximum was lowered afterwards.

**When** each is posted.

**Then** each is refused, and the operation and the value are named.
