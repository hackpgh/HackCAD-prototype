---
id: TC-1
title: Roll back, insert, return
verifies: [C1, C3, C4, C5, C6]
---

Qt Test.

**Given** a part with Sketch 1, Extrude 1 and Pattern 1 (3 copies).

**When** Extrude 1 is clicked, a 2 mm fillet is added on an edge of the extrude, and Roll to end is clicked.

**Then** after the click one body without copies is shown; the bar reads Sketch 1, Extrude 1, Fillet 1, Pattern 1; at the end all three copies are rounded, and undo twice brings back the state before the fillet.
