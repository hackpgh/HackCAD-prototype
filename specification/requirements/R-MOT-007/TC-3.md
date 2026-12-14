---
id: TC-3
title: A longer rail
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** the motor at the left end, and a second one at the right end.

**When** rail_len is changed from 600 to 800 mm.

**Then** the first stays at -32, and the second moves by 200 mm.
