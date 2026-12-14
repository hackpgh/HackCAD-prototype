---
id: TC-3
title: Mesh check
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the pair at 40 mm, then at 39.8 mm, and at 41.5 mm.

**When** each is checked.

**Then** the first has no collision, the second reports an overlap with its angle, and the third a loss of contact; moving the gears marks the earlier result as out of date.
