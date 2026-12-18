---
id: TC-1
title: The operations
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** blocks A and B of 20 × 20 × 20 mm, B moved by 10 mm in X; different materials.

**When** Join, Cut and Intersect are used, and Cut with Keep the other bodies.

**Then** the volumes are 12,000, 4,000 and 4,000 mm³; the result has A's ID, name and material; there is one body, and in the last case two.

Test: `mirror_test` `join_cut_and_intersect`; in the window `viewport_pattern_test` `combineCutsOneWithAnother`.
