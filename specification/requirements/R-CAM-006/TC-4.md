---
id: TC-4
title: A member says what the cut asks
verifies: [C5, C8]
---

**Runner.** Qt Test (shell)

**Given** a job without shapes to cut, and a 1/4 in flat bit in the space library.

**When** a member types 3/4 in for the narrowest place and 1/2 in for the depth of a pocket.

**Then** the bit is recommended, and the reason names the 3/4 in.
