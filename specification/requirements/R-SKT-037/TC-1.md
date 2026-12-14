---
id: TC-1
title: Rail, beam and nut
verifies: [C1, C3, C5]
---

Framework: Qt Test.

**Given** a sketch on the outer face of a 40 × 80 C-beam rail, an X beam and a lead screw nut, each with named features.

**When** the rail's two outer V-slots, the beam's end holes and the nut's mounting holes are ticked.

**Then** the sketch holds the slot lines and the holes at the positions of the parts within 1e-6 mm, the rows are ticked, and each tick was one undo step.
