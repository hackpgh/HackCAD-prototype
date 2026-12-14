---
id: TC-3
title: Faces in any direction
verifies: [C6]
---

GoogleTest, core.

**Given** an L-shaped face on the bottom and one on a slanted side of a body.
**When** each is exported.
**Then** all z values are 0, the lower left corner of the extents is (0, 0), and the L has the same handedness as when the face is viewed from outside.
