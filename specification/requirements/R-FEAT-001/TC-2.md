---
id: TC-2
title: Faulty outlines
verifies: [C2]
---

GoogleTest.

**Given** three sides of a rectangle; a figure-eight outline; a rectangle.

**When** they are extruded by 10, 10 and 0 mm.

**Then** the errors are open_profile, self_crossing and zero_distance, and no shape is returned.
