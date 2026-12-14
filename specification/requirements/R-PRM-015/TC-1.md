---
id: TC-1
title: Click a row
verifies: [C1, C3]
---

Framework: Qt Test.

**Given** the four bins, with the model at 2 × 1 × 3.

**When** Tools is clicked; units_h is set to 5 by hand; undo is pressed twice.

**Then** the model is 3 × 2 × 6 and Tools is highlighted; then no row is; then the model is back at 2 × 1 × 3 with Bits highlighted.
