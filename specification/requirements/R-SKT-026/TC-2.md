---
id: TC-2
title: Follow a change
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** a sketch on a rail's end face, with the rail's 20 × 40 profile projected and a rectangle 5 mm outside it on each side.

**When** the rail's profile becomes 40 × 40.

**Then** after the rebuild the projected outline is 40 × 40 and the rectangle is 50 × 50.
