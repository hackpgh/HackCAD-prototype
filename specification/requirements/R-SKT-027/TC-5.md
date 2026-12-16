---
id: TC-5
title: Rules that cannot follow
verifies: [C8]
---

Framework: GoogleTest. In `projection.rules_that_cannot_follow_stay`.

**Given** a line of fixed length tied to two projected edges that are 40 apart.

**When** the part becomes 90 wide, and then 40 again.

**Then** at 90 the drawn line has not moved, no rule is gone and the sketch is in conflict; at 40 every rule holds again.
