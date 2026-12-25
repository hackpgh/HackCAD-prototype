---
id: TC-3
title: A held angle stays through other changes
verifies: [C3, C7]
---

Framework: GoogleTest.

**Given** a hexagon with its angle held by the parameter tilt = 15°.

**When** its number of sides becomes 8, its width 50 mm, the project is written and read again, tilt becomes 20°, and the size is removed.

**Then** the first corner is at 15° until tilt changes and then at 20°; the angle is among the rules of the sketch; after it is removed the polygon has one more degree of freedom.
