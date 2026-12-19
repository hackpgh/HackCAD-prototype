---
id: TC-5
title: The axes of the origin and of the sketch
verifies: [C1, C3, C6]
---

Qt Test and core test.

**Given** a rectangle in a sketch on the Top plane, and another in a sketch 30 mm above it.

**When** R is pressed, the profile clicked, and then empty space, the X or Y line of the origin, the Z line, or the sketch's x or y.

**Then** a click on empty space takes nothing and the hint bar says what can be clicked; the line under the pointer is lit; a click on Y or X takes it and the panel shows "Y" or "X", and Enter adds a ring about it; in the raised sketch "Sketch x" and "Sketch y" are taken, and X and Z are refused with "Z does not lie in the plane of Sketch 1. Click an axis in it". The core turns a region about origin-x, origin-y or origin-z by its volume, and refuses an axis out of the plane.
