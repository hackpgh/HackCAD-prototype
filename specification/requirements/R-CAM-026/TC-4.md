---
id: TC-4
title: One file per bit
verifies: [C1, C12, C13]
---

**Runner.** GoogleTest (core)

**Given** the same three-bit job in the mode "one file per bit".

**When** it is posted.

**Then** files 01, 02 and 03 are in running order, each has one bit, a full start and end and no bit change, and 02 and 03 tell the member to touch off Z.
