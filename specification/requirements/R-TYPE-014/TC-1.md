---
id: TC-1
title: Three, six, gone
verifies: [C1, C2, C5]
---

Qt Test, shell, with edges selected, so that Fillet waits for nothing.

**Given** a new member.
**When** Fillet is committed seven times, the second of them undone at once and done again; the hint is requested at each start; then Extrude's hint is requested; and then hints are reset.
**Then** the undone use is not counted; uses 1 to 3 have the full hint, 4 to 6 the short one; the seventh counted start has none; Extrude has the full hint; and after the reset Fillet has it again.
