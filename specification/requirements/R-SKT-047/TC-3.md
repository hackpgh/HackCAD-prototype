---
id: TC-3
title: Shapes and arrows
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-1 selected.

**When** the view is drawn, and the sketch is then extruded 10 mm.

**Then** the circle is drawn 2 px wide in the accent colour and its disc filled in it at 15 %; at the sketch's origin a red, a green and a blue arrow are 40 px long on screen along X, Y and the normal; the new body lies on the side of the face the blue arrow points to.
