---
id: TC-4
title: Scale or units
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** squares that measure 49.0, 1.97, and 1270 mm instead of 50.

**When** each is entered.

**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1 and send the member to the units.
