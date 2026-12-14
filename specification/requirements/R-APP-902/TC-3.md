---
id: TC-3
title: A failing test fails the command
verifies: [C4]
---

**Given** a fixture project that registers one passing and one failing GoogleTest case.
**When** `ctest --test-dir build` runs.
**Then** it runs both, reports the failing one by name, and exits with a code other than 0; with the expectation corrected it exits with 0.
