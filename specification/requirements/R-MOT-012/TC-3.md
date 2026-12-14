---
id: TC-3
title: Bars
verifies: [C5, C6, C8]
---

**Runner.** GoogleTest (core)

**Given** thickness 3, width 6, pin 2 mm with running fit, layers on.

**When** links are made, and the crank is turned through 360 degrees.

**Then** there are three bodies 3 mm thick and 6 mm wide, with holes at 6, 30 and 18 mm centres, no bar touches another, and changing rocker_l changes the rocker.
