---
id: TC-3
title: Closed loop
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** 20-tooth pulleys 98 mm apart, stock lengths of 200, 240 and 280 mm, and an idler slot of ±5 mm; and then pulleys 110 mm apart.

**When** a closed loop is chosen.

**Then** the first takes 240 mm and says to move the idler 2.0 mm away; the second is refused, because 10 mm is more than the slot allows.
