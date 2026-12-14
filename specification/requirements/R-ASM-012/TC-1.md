---
id: TC-1
title: Counting
verifies: [C1, C3, C6]
---

**Runner.** GoogleTest (core)

**Given** eight parts: six held completely, one without constraints, and one with a distance in X only.

**When** the states are requested through the C interface.

**Then** there are 6 placed, 1 partly placed with up-down and turn as free directions, and 1 free.
