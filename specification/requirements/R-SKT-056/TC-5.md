---
id: TC-5
title: Measuring from the origin
verifies: [C8]
---

Framework: Qt Test.

**Given** an open sketch with a rectangle and a local origin at its corner, in millimetres.

**When** the rulers, a dimension from the opposite corner to the origin and the Revolve axis list are read, and the sketch is selected outside sketch mode.

**Then** the rulers read 0 at the corner, the dimension reads the rectangle's size, Sketch x and Sketch y of Revolve and the arrows of the selected sketch are at the plane's own 0,0, and the sketch lies where it did in the model.
