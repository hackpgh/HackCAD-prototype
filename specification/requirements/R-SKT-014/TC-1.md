---
id: TC-1
title: The second slot
verifies: [C1, C5, C6]
---

Framework: GoogleTest.

**Given** a fully defined 19.05 × 355.6 rectangle centred at x = −190.5, and a construction line at x = 0.

**When** it is mirrored across the line, and then the original's width becomes 20.

**Then** the copy is centred at x = 190.5 and the state is `defined`; afterwards the copy is 20 wide.
