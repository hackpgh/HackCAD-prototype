---
id: TC-1
title: Centre a display under the window
verifies: [C2, C3, C4]
---

Framework: GoogleTest.

**Given** a board sketch with a 40 × 30 rectangle, and the case's sketch with a 50 × 35 window centred at (12, 20), shown as a reference.

**When** the rectangle's centre is made coincident with the window's centre, and then the window moves to (15, 22).

**Then** the rectangle is centred at (12, 20) and then at (15, 22), and the reference adds no freedom.
