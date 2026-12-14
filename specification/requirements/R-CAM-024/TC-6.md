---
id: TC-6
title: Reversed axis
verifies: [C15, C16, C17]
---

**Runner.** GoogleTest (core)

**Given** a circle cut clockwise at (50, 30), on a profile with X reversed, one with X and Y reversed, and one with an X scale of 1.02.

**When** each is posted.

**Then** X reversed gives G3 centred on X -50; both reversed gives G2 centred on (-50, -30); the scaled one has no G2 or G3, and its points lie on the stretched circle within 0.005 mm.
