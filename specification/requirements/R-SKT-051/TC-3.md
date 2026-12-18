---
id: TC-3
title: The planes reach around the model
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the project of TC-1, the board's corner at the origin, and an empty 3D print project.

**When** the Sketch tool waits in each, and in the first the Top plane is clicked 2 in beyond the board's far end, where no body is.

**Then** in the first the three planes are squares about the origin whose half side is the board's largest distance from the origin plus 10 % of its 20 in length; in the empty project they are 100 mm across; the click starts a sketch on the Top plane.
