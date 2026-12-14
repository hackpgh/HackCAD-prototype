---
id: TC-8
title: Only a complete run counts
verifies: [C11, C12]
---

**Runner.** GoogleTest (core)

**Given** a clean job.

**When** its simulation is cancelled at 90%, fails for lack of memory, and is then completed.

**Then** the state is "not simulated" twice and then "passed"; changing a single feed value makes the stored fingerprint differ.
