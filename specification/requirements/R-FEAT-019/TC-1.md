---
id: TC-1
title: Motor end and rail
verifies: [C1, C2, C3, C4]
---

GoogleTest.

**Given** an end plate at X 0 on a rail of rail_len = 600 along X, with four holes to one side.

**When** the plate is mirrored about the rail's middle plane; rail_len becomes 800; one hole becomes larger.

**Then** the copy lies at X 600, then at 800, has the same volume as the original (± 1e-6 relative), its holes on the mirrored side, and follows the change of the hole.

Test: `mirror_test` `follows_the_rail_and_the_plate`; about a plane, `of_steps_about_a_plane`; in the window `viewport_pattern_test` `mirrorAcrossAPlane`.
