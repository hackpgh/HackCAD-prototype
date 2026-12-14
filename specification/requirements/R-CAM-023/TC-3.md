---
id: TC-3
title: A machine that is not ready
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a clean job on a machine without travel, feeds, spindle range and bit-change commands, and then with its travel, feeds and spindle range filled in.

**When** each is posted.

**Then** the first refusal names the travel and the bit-change commands; the second names only the bit-change commands; no file is written.
