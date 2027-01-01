---
id: TC-4
title: Scale, or units and steps
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** squares that measure 49.0, 1.97, and 1270 mm instead of 50.

**When** each is entered.

**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1, send the member to the units and name the steps per millimetre. A Z movement of 19.2 mm instead of 20 is corrected to a scale of 1.0417, one of 19.5 mm is right, and one of 40 mm changes nothing.
