---
id: TC-3
title: Run time
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a job with 1000 mm of cutting at 1000 mm/min, 500 mm of rapids at 5000 mm/min and one bit change.

**When** the time is estimated.

**Then** it is within 10% of a calculation in the test that follows the same moves in small steps of time, and the value includes 30 s for the change.
