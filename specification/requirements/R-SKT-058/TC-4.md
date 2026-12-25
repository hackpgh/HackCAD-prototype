---
id: TC-4
title: Enter holds the angle that is shown
verifies: [C4, C6, C9]
---

Framework: Qt Test.

**Given** a hexagon of width 40 mm centred at (10, 5), first corner at 0°, its angle free.

**When** Angle gets the focus and is left; Enter is pressed in it twice; 15*3 is entered; Turn is clicked; 400 is entered.

**Then** leaving adds no rule; the first Enter adds one and the second none; the first corner is at 45° after the formula and at 75° after Turn, where the field shows 75°; 400 is refused with the reason under the field, and the first corner stays at 75°.
