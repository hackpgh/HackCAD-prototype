---
id: TC-3
title: Nothing is made up
verifies: [C7, C8, C9, C10]
---

**Runner.** GoogleTest (core)

**Given** a bit with no chip load for brass, and a job with a feed of 1800 mm/min.

**When** brass is chosen, and the feed is edited to 0, -5, NaN and 99999 in turn.

**Then** the operation asks for a chip load and has no feed; every edit is refused and 1800 is kept.
