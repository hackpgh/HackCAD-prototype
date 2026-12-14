---
id: TC-3
title: Cancel
verifies: [C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** the calculation of TC-2.

**When** it is cancelled after 5 s, and another operation is edited meanwhile.

**Then** it stops within 1 s, the state is "not calculated", there is no path, posting is refused, and the edit was not held up.
