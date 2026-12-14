---
id: TC-M1
title: A change on the Shapeoko
verifies: [C2, C5, C6, C7]
---

**Runner.** manual, on the machine

**Given** the Shapeoko 3 XL with its profile checked against the machine (R-CAM-004.TC-M1), two bits of clearly different length, foam as the work, and a second person at the emergency stop.

**When** a dry run with one change is run, and then a cut 1 mm deep with each bit.

**Then** the spindle stops and is clear before the change, the job waits while the member fits the new bit and touches off Z, the spindle runs again before the bit goes down, and both cuts are 1 mm deep within 0.1 mm.
