---
id: TC-6
title: Straight to the interface
verifies: [C8, C9, C10, C11]
---

**Runner.** GoogleTest (core)

**Given** a job with three different reasons, and a write-protected marker file in the folder.

**When** posting is called through the C interface with every combination of its options.

**Then** it is refused every time with all three reasons and their codes, and the folder's contents and dates are the same.
