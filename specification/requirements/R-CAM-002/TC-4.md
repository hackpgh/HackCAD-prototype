---
id: TC-4
title: Unknown travel is not a fit
verifies: [C7, C8]
---

**Runner.** Qt Test (shell)

**Given** Job setup is open.

**When** the Genmitsu profile without travel is chosen, and then a 40 x 15 in blank on the Shapeoko.

**Then** the first shows "not ready: travel missing" with no check mark and allows Create job; the second shows both sizes in red and Create job is unavailable.
