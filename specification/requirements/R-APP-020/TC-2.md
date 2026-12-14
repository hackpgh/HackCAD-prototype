---
id: TC-2
title: Nothing is sent by default
verifies: [C2, C3, C4]
---

CI on Linux, in a network namespace that records every connection attempt.

**Given** a new member profile.
**When** the acceptance scripts of the Gridfinity tutorial (S7) run from start to finish; then the update check is turned on and the app is restarted.
**Then** the scripts pass with zero connection attempts; afterwards there is exactly one request, containing only the app version and system type.
