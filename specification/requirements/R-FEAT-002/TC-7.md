---
id: TC-7
title: A negative distance goes the other way
verifies: [C9]
---

Framework: Qt Test (viewport_extrude_test aNegativeDistanceGoesTheOtherWay).

**Given** a part with a sketch of two rectangles, the view from above, and Extrude open with one region picked.

**When** "-6" is typed into the distance field and Enter is pressed.

**Then** Extrude ends with a step extrude-1 whose body reaches from z = -6 to z = 0 within 1e-6 mm, and the step's settings hold the distance 6 with the way reversed, not a negative length.
