---
id: TC-3
title: A blank that does not hold the part
verifies: [C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the 20 x 14 in part.

**When** a margin of -1 mm is set, and then a stock item of 19 x 15 in is chosen.

**Then** both are refused; the second names the X side and a shortfall of 1 in.
