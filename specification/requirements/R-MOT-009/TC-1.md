---
id: TC-1
title: The camera at full travel
verifies: [C3, C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the slider with a camera envelope that is 12 mm from the idler end plate at 500 mm.

**When** the full travel is run with reference bodies on and off.

**Then** there are no collisions, the 12 mm at 500 mm is reported, and with them off it is not.
