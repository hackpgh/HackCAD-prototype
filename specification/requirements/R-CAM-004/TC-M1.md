---
id: TC-M1
title: The Shapeoko's values match the machine
verifies: [C6]
---

**Runner.** manual, on the machine

**Given** the space's Shapeoko 3 XL, homed or at its front-left end, with no bit fitted.

**When** staff jog X, Y and Z from end to end, read the position, and check the spindle switch and how the sender behaves at a pause.

**Then** each travel is at least the profile's value, the spindle control matches, and Z can be touched off again at a pause; any difference is corrected in the profile before the first cut.
