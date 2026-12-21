---
id: TC-1
title: The default origin
verifies: [C1]
---

Framework: Qt Test.

**Given** a sketch on the Top plane, one on the Front plane at an offset of 15 mm, and one on the top face of a 40 × 20 × 10 mm box at the origin.

**When** the origin of each is read.

**Then** it is the plane's 0,0 for the first two and the face's centroid (20, 10) of the box for the third, and none is stored as local.
