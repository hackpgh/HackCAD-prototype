---
id: TC-4
title: What can be a condition
verifies: [C5, C7]
---

Framework: GoogleTest.

**Given** wall = 2 and magnets = no.

**When** wall is set as a condition; then magnets is deleted and replaced by its value.

**Then** the first is refused with "A condition needs a yes/no parameter"; afterwards Magnet holes has no condition and is suppressed. Replaced while met, the condition goes and the holes stay on; replaced by lid, lid is the condition.
