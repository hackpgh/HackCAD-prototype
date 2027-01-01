---
id: TC-2
title: When it is refused
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** profiles without travel Z, without units, with 40 mm of X travel, with 59.9 mm of Z travel, and one that lacks only the bit-change block.

**When** the test is requested for each.

**Then** the first four are refused with the reason; the last is written, and posting a job to it is still refused.
