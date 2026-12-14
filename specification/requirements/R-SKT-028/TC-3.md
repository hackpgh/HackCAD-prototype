---
id: TC-3
title: Ghost, switch and value
verifies: [C4, C5, C6]
---

Framework: Qt Test.

**Given** a circle of radius 11 with D pressed.

**When** the circle is clicked, right-clicked while placing, clicked to place, and 12 and Enter are typed; a second circle of radius 5 is dimensioned with Enter only.

**Then** the ghost reads Ø22 and then R11; the first circle has a radius of 12; the second has a driving Ø10.
