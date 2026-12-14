---
id: TC-2
title: When it is refused
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** profiles without travel Z, without units, with 40 mm of X travel, and one that lacks only the bit-change block.

**When** the test is requested for each.

**Then** the first three are refused with the reason; the fourth is written, and posting a job to it is still refused.
