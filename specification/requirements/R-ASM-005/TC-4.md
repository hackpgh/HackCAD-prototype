---
id: TC-4
title: Limits the wrong way round
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** the limits 0 and 500.

**When** the lowest is set to 600.

**Then** it is refused, and 0 to 500 stay in use.
