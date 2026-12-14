---
id: TC-2
title: A case around a board
verifies: [C3]
---

Framework: GoogleTest.

**Given** a projected board outline of 220 × 85 with 2 mm corners.

**When** it is offset by 10, and then the source board becomes 230 wide.

**Then** the outline is 240 × 105 with 12 mm corners, and then 250 × 105.
