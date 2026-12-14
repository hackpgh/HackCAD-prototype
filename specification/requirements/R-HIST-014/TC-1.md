---
id: TC-1
title: The strip and its chips
verifies: [C1, C2]
---

Qt Test.

**Given** Sketch 1, Extrude 1, Fillet 2, Shell 1, and an independent Sketch 2 with Extrude 3.

**When** Sketch 1 is opened and the chip Shell 1 is clicked; the wall is changed and OK clicked.

**Then** the strip reads Extrude 1, Fillet 2, Shell 1 and not Extrude 3; after OK Sketch 1 is still open and the wall has changed.
