---
id: TC-1
title: A floating rectangle
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a 50 × 30 rectangle with both sizes set and no position, selected.

**When** the arrow items are read.

**Then** there is one left-right and one up-down arrow on the shape, and none on its edges.
