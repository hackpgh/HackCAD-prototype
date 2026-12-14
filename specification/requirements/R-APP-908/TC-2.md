---
id: TC-2
title: The core suite passes on both targets
verifies: [C1, C3, C5]
---

**Given** a push with the full core test suite.
**When** the two smoke jobs run.
**Then** the simulator and Node runs report the same number of GoogleTest cases as the Linux job, all passed, and the `wasm` summary shows the module size in MB.
