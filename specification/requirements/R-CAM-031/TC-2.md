---
id: TC-2
title: Sizes
verifies: [C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a 200 x 100 pixel picture and 19 mm stock.

**When** the width is set to 100 mm; a depth of 0, and then a depth of 15 mm with a base of 6 mm, are set.

**Then** the height becomes 50 mm, and both depths are refused with the reason.
