---
id: TC-4
title: Depths that cannot be
verifies: [C5]
---

**Runner.** GoogleTest (core)

**Given** a pocket, a bored hole, a countersink and a contour through the part in blanks that are thicker than the part.

**When** a depth is typed that ends above the part, above the hole, below the hole's floor, is not the depth of the screw head, or lies between the underside of the part and the end of the cut through it.

**Then** each is refused with a reason that counts from the top of the blank, and the depth of the screw head typed as shown is accepted. The thickness of the part or of the blank, typed for the contour, is accepted as "through".
