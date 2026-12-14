---
id: TC-2
title: Tune it
verifies: [C4, C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** the study of TC-1.

**When** rocker_l is changed to 15 mm, and the study is run again.

**Then** it is marked out of date first, then the range is 51.0 degrees within 0.1, and the earlier curve is dashed.
