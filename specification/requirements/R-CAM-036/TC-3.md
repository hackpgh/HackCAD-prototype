---
id: TC-3
title: Missing drill and tight edge
verifies: [C4, C5, C6, C9]
---

**Runner.** GoogleTest (core)

**Given** a board with a 1.3 mm hole, no drill nearer than 1.5 mm, and a trace 0.1 mm from the edge; and a board whose 1.5 mm hole cuts 0.05 mm into a trace that is not its own.

**When** the job is made.

**Then** the drilling operation "needs a bit" and names 1.5 mm, and the outline reports the trace and the 0.1 mm; the hole in the second board is named and posting is blocked.
