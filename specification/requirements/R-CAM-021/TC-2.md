---
id: TC-2
title: Any moment
verifies: [C2, C6]
---

**Runner.** GoogleTest (core)

**Given** the two-setup job.

**When** the scrubber is moved to 70%, and then the job is played from the start to 70%.

**Then** the height fields are equal, each within 100 ms, and at the start of setup B the pockets of setup A are on the underside.
