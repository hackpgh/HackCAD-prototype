---
id: TC-2
title: Any order
verifies: [C2, C3, C4, C5]
---

Qt Test, shell, with the split tool: 1 pick the body, 2 place the plane, 3 choose pins.

**Given** guided mode on and a body selected, so that step 1 is done.
**When** pins are chosen first, then the plane is placed, then the plane is cleared, and then guided mode is turned off.
**Then** the ticks are 1 and 3; then 1, 2 and 3; then 1 and 3, with 2 marked as next; no field was disabled; and at the end the card is gone and the Why line under the clearance is still there.
