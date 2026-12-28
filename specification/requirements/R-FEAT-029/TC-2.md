---
id: TC-2
title: Metric scale and left-right rule
verifies: [C3, C6]
---

GoogleTest.

**Given** a 300 mm bar and the router table.

**When** a 300 mm scale with ticks every 1 mm and numbers every 10 mm is made; Left-right rule is switched on and off.

**Then** there are 301 ticks and 31 numbers; ticks at 10 mm are longer than those at 5, and these longer than the others; the rule appears and disappears.

Automated: core tests `artwork.a_ruler_of_300_mm` and, for the left-right rule, `artwork.a_fence_scale_follows_the_bit_opening`; shell test `viewport_artwork_test`, `aRuler`.
