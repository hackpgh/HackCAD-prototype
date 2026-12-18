---
id: TC-2
title: What went wrong
verifies: [C3, C4]
---

GoogleTest.

**Given** a box with a 3 mm wall; a kernel adapter in which the blend fails but the standard corner works.

**When** a radius of 5 mm is used on an edge of the wall; a blend is asked for in the second case.

**Then** the first error holds the edge's name, 5 mm and 3 mm. The second has code blend_failed, and the first suggested fix is "Use standard corners", which builds.

Test: `fillet_test` `fillet.what_went_wrong_names_the_edge_the_radius_and_the_room`; the failing blend comes from `model_rounds::set_blend`.
