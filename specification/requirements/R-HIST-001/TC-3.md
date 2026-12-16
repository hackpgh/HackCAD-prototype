---
id: TC-3
title: Repeatable with a small cache
verifies: [C6, C7]
---

GoogleTest `eval.gives_the_same_with_a_small_cache`; `eval.the_order_of_rebuilds_does_not_matter` compares rebuilds in different orders.

**Given** the 50-step benchmark part.

**When** it is evaluated five times with a 512 MB cache and five times with a 1 MB cache.

**Then** all ten naming maps are identical, face and edge counts are equal, volumes differ by less than 1e-9 relative, and the cache never holds more than its limit after an evaluation.
