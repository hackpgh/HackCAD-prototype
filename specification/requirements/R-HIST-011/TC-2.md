---
id: TC-2
title: Orange where the change is, one camera
verifies: [C1, C2, C3]
---

GoogleTest with the off-screen renderer.

**Given** a 40 × 40 × 20 mm box with a 10 mm hole through the top as step 2 and a 30 mm high boss as step 3.

**When** the pictures are drawn at scale 1 and 2.

**Then** they are 160 × 110 and 320 × 220 px; a corner of the box lies on the same pixel in all three (± 1 px); in picture 2 more than 90% of the orange pixels lie on the hole and the top face around it.
