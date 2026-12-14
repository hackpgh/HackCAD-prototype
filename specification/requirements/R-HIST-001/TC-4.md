---
id: TC-4
title: Fifty steps in one second
verifies: [C8]
---

GoogleTest benchmark on the hardware-floor runner.

**Given** the 50-step benchmark part and an empty cache.

**When** it is evaluated 10 times, with the cache emptied before each run.

**Then** the median time is under 1,000 ms.
