---
id: TC-7
title: A later feature fails
verifies: [C1, C3]
---

Framework: GoogleTest.

**Given** the box and sketch of TC-6 with the square extruded twice, and the second extrude moved 500 mm off the box so that it fails.

**When** the sketch's place is asked; the box's height becomes 12 while that extrude still fails; and the project is saved and opened.

**Then** the sketch lies at (50, 30, 10) and then (50, 30, 12), never at the origin, and has neither the status `face lost` nor a last known plane, also after opening.
