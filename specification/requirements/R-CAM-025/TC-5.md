---
id: TC-5
title: Hidden spindle starts
verifies: [C14]
---

**Runner.** GoogleTest (core)

**Given** a profile that lists M13, M14, M98 and M103 as known.

**When** each of them, M3 or M4 stands in any block that does not start the spindle, also as M03, M013 or m13.

**Then** the template is refused with the block, the line and the command; and a dry-run file that has one all the same is not saved.
