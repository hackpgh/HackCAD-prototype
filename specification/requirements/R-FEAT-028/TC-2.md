---
id: TC-2
title: Round a cylinder
verifies: [C2]
---

GoogleTest.

**Given** a Ø50 cylinder and a 40 mm wide rectangle as artwork.

**When** it is raised by 1 mm.

**Then** it covers 91.67° (± 0.05°) of the circumference and its outer face has a radius of 26 mm.

Automated: core tests `Relief.a_cylinder_keeps_the_lengths` and `artwork.regions_of_a_sketch_and_words_round_a_rod`.
