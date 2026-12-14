---
id: TC-2
title: An incomplete machine is not ready
verifies: [C3, C8]
---

**Runner.** GoogleTest (core)

**Given** a profile "Desk mill (test)" in the mode "one file per setup", with a bitsetter, and with no travel, feeds, spindle range or bit-change block.

**When** it is read, and then given travel 300 x 180 x 45 mm, feeds and a spindle range.

**Then** it is Not ready at first, naming travel X, Y and Z, both feeds, the spindle range and the bit-change block; afterwards it is still Not ready and names only the bit-change block.
