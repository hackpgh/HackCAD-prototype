---
id: TC-1
title: A dovetail with 0.2 mm
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** two 60 × 40 × 20 blocks that meet on a plane with a fastened joint; a trapezoid drawn on that plane, 10 wide at the base, 16 at the top and 8 high; a depth of 5 and a clearance of 0.2 per side.

**When** the interface is built with the first block adding it.

**Then** the first block's volume grows by 104 × 5 = 520 mm³ within 0.1; the second block's recess is the trapezoid offset outwards by 0.2 and 5.2 deep; the distance between the two bodies' flanks is 0.2 within 1e-3.
