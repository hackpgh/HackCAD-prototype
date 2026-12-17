---
id: TC-2
title: The plane around the shapes
verifies: [C2]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-1, whose circle spans 30 mm, and an empty Sketch 4 on the Front plane.

**When** each is selected in turn.

**Then** for Sketch 2 the rectangle lies in the side face's plane along the sketch's axes, 39 × 39 mm (30 mm and 4.5 mm on every side), in the plane colour at 12 % with a 1 px border; for Sketch 4 it has the size of the origin planes and is centred on the sketch's origin.
