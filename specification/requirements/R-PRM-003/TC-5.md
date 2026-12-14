---
id: TC-5
title: Speed
verifies: [C6]
---

Framework: GoogleTest.

**Given** 500 parameters in chains of ten.

**When** the first of each chain is changed, 100 times.

**Then** the 95th percentile of the evaluation time is under 5 ms on the CI reference runner.
