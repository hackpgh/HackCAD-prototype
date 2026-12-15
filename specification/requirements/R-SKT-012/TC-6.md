---
id: TC-6
title: A length goes to the corner
verifies: [C9]
---

Framework: GoogleTest, `sketch_fillet.a_length_goes_to_the_corner`.

**Given** a 100 × 60 rectangle whose lower side has a length of 100 and whose right side a height of 60.

**When** both lower corners get a fillet, of 8 and of 10.

**Then** the length is a distance of 100 between the two construction points, the height is still 60, and the straight part of the lower side is 82 long.
