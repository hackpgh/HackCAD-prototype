---
id: TC-1
title: One file per setup
verifies: [C1, C2, C3, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a job with three bits, and a test template whose bit-change block is "M0 (TEST CHANGE T{tool_number})", with bitsetter and started by the controller.

**When** it is posted.

**Then** there is one file; at both changes the interpreter finds a Z move to the safe height, spindle stop, wait, the test block, the modes again, a Z move, spindle start with its wait, X and Y, and then the move down.
