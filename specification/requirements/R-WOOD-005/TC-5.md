---
id: TC-5
title: One joint between two parts
verifies: [C8]
---

GoogleTest. Automated: core tests `joint.parts_apart_and_grooves_too_deep_are_refused` and `joint.a_table_frame_gets_eight_mortise_and_tenon_joints_in_one_step`.

**Given** a shelf joined to a side with a dado,
**when** a dowel joint between the same two parts is asked for,
**then** it is refused as they are joined already.
