---
id: TC-5
title: The maker is suppressed
verifies: [C8]
---

GoogleTest `resolver.says_when_the_maker_is_suppressed`.

**Given** the plate with a joined block (extrude-3) and a fillet on an edge of the block.

**When** extrude-3 is suppressed.

**Then** the result is lost with the reason "extrude-3 is suppressed", and no candidate was scored.
