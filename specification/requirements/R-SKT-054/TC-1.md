---
id: TC-1
title: The Top, Front and Right planes
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** Sketch 1 open on the Top plane, then Sketch 2 on the Front plane and Sketch 3 on the Right plane, each with a 100 × 60 mm rectangle, at 100 % interface scale.

**When** the layers of the view are read for each.

**Then** on the Top plane the lines are red along x and green along y; on the Front plane red along x and blue along y (the Z line); on the Right plane green along x (the Y line) and blue along y; each is 1.5 px wide at 70 % opacity, spans the view, lies over the grid and the region fill and under the rectangle's curves, and no line is drawn twice where two coincide.
