---
id: TC-3
title: Chamfer instead
verifies: [C5]
---

GoogleTest.

**Given** a fillet on an edge that the adapter refuses at every size.

**When** the repair list is requested and its first entry applied.

**Then** the first entry is a chamfer on the same edges, and the step builds as a chamfer.
