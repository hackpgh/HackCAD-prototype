---
id: TC-4
title: What can be a condition
verifies: [C5, C7]
---

Framework: GoogleTest.

**Given** wall = 2 and magnets = no.

**When** wall is set as a condition; then magnets is deleted and replaced by its value.

**Then** the first is refused with "A condition needs a yes/no parameter"; afterwards the pattern has no condition and is suppressed.
