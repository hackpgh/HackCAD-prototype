---
id: TC-7
title: An outline after a facing in the setup before
verifies: [C6, V2]
---

**Runner.** GoogleTest (core)

**Given** a blank that is 3 mm thicker than the part, faced in the first setup, and the outline in the second setup, for each way of turning the blank and with the zero on top and at the underside.

**When** the blank is cut in the order of the setups.

**Then** the outline ends 0.5 mm below the thinner blank, its shown depth and the moves above it count from the new top, and no move meets the part or goes lower.
