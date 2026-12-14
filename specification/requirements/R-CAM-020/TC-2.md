---
id: TC-2
title: Uncut stock
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 50 x 50 mm pocket with 3.175 mm corners, whose path leaves out a 5 mm strip, and the same pocket cleared completely with a 12.7 mm bit.

**When** both are simulated.

**Then** the first reports the strip; the second reports no finding, and a note about the corners.
