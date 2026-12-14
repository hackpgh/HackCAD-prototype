---
id: TC-1
title: Ghost cut
verifies: [C1, C2]
---

Qt Test.

**Given** a plate and a NEMA 17 as Footprint.

**When** it is dragged over the plate in 20 movements and Esc is pressed twice.

**Then** after each movement the red ghost of bore and four holes lies under the motor within 100 ms; afterwards revision and plate are unchanged.
