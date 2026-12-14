---
id: TC-3
title: A narrow gap
verifies: [C6, C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** two nets 0.12 mm apart and the same bit.

**When** isolation is made.

**Then** the gap is marked with 0.12 and 0.154 mm, it is not cut, posting is blocked, and a depth of 0.065 mm is not offered because it still needs 0.135 mm.
