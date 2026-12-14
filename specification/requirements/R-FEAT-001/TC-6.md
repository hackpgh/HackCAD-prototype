---
id: TC-6
title: Holes, directions and numbers that cannot be used
verifies: [C8]
---

GoogleTest, `kernel_errors.holes_in_the_wrong_place`, `.distances_and_directions` and `.numbers_that_cannot_be_used`.

**Given** an 80 × 40 mm rectangle.

**When** it is extruded with a Ø10 hole beside it, with a Ø10 hole inside a Ø20 hole, along its own plane, and by a distance that is not a number.

**Then** the errors are hole_outside twice, direction_in_plane and bad_input, and no shape is returned.
