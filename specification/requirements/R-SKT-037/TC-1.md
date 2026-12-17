---
id: TC-1
title: Rail, beam and nut
verifies: [C3, C5]
---

Framework: Qt Test.

**Given** a sketch on the Top plane above a rail, an X beam and a lead screw nut made in the project, each with named cuts: the rail's "Outer V-slot, left" and "Outer V-slot, right", the beam's "End holes" (4) and the nut's "Mounting holes" (4).

**When** the rail's two outer V-slots, the beam's end holes and the nut's mounting holes are ticked.

**Then** the sketch holds the slot lines and the holes at the positions of the parts within 1e-6 mm, the rows are ticked, and each tick was one undo step.
