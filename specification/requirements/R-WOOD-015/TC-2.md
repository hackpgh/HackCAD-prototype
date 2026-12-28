---
id: TC-2
title: Which bit
verifies: [C4, C5]
---

GoogleTest.

**Given** a 1 in wide ring segment, and a shape with a neck 3/32 in wide,
**when** the bit is chosen automatically, and then 1/8 is forced for the second,
**then** 1/4 in is chosen for the first and 1/16 in for the second, and the forced choice marks the neck.

Automated: core tests `Inlay.the_largest_bit_that_reaches_everything_is_chosen` and `InlayShape.the_largest_bit_that_reaches_everything`; shell test `viewport_inlay_test`, `aBitThatDoesNotReach`.
