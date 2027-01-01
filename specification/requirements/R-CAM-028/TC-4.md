---
id: TC-4
title: The sheet of a circuit board
verifies: [C7, C9]
---

**Runner.** Qt Test (shell)

**Given** a job with an isolation and holes, and a job without an isolation.

**When** their sheets are made.

**Then** the first has the box "For a circuit board" with the flat blank, the dust and the meter, on one page; the second has no such box.
