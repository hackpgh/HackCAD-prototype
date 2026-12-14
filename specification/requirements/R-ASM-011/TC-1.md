---
id: TC-1
title: Display and opening
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a case with a 70 x 40 mm opening centred at (60, 30), and a display.

**When** Centre on is applied, and the opening is moved to (65, 30) and widened to 74 mm.

**Then** the display's centre is at (60, 30), and then at (65, 30), within 0.001 mm.
