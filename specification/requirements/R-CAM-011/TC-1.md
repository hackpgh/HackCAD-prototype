---
id: TC-1
title: The table top's outline
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 508 x 355.6 mm outline in 19.05 mm stock with a 6.35 mm bit.

**When** the path is made with the defaults.

**Then** the cut runs 3.175 mm outside the line, and four tabs, each at least 6 mm wide and 2 mm high, are left.
