---
id: TC-1
title: Travel box
verifies: [C1, C2, C3, C5]
---

GoogleTest and off-screen renderer.

**Given** the Shapeoko 3 XL from the library.

**When** it is inserted, and Part is requested as its mode.

**Then** it is a Reference and the other mode is refused; the travel box has the place and size stated in its data (± 0.1 mm); its dashed edges are drawn, and disappear when Travel envelope is off.
