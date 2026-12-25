---
id: TC-1
title: A hexagon is turned by typing and by the button
verifies: [C1, C2, C4, C8]
---

Framework: Qt Test.

**Given** a sketch with a hexagon of width 40 mm centred at (10, 5), first corner at 0°, its centre dimensioned from the origin, no tool on.

**When** a side is right-clicked and Turn polygon… chosen; 30 is typed and Enter pressed; Turn is clicked; undo is pressed twice.

**Then** Angle has the focus and shows 0°; after Enter the first corner is at 30° and a side is vertical; after Turn it is at 60°; the centre stays at (10, 5) and the width at 40 mm within 1e-6 mm; each change is one undo step, and after two undos the first corner is at 0° and the angle is free.
