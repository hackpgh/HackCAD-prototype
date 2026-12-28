---
id: TC-1
title: Fence scale
verifies: [C1, C2, C4, C5, C7]
---

GoogleTest.

**Given** the router table top with a bit opening.

**When** Fence scale is chosen and the opening clicked; then the opening is moved by 1 in to the back.

**Then** there are two rules with 31 ticks and the numbers 0 to 7 each; the tick for 7 1/2 lies 190.500 mm (± 0.001) behind the bit centre; the depth is 0.508 mm; tops of the numbers point to the back; everything moves by 1 in.

Automated: core test `artwork.a_fence_scale_follows_the_bit_opening`, which also has C6 and C7; shell test `viewport_artwork_test`, `aFenceScale`.
