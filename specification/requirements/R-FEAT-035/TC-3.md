---
id: TC-3
title: Refused
verifies: [C4, C5]
---

GoogleTest.

**Given** block pairs that are 1 mm apart, that share only an edge, and two equal blocks.

**When** the first two are joined and the third is cut.

**Then** the codes are bodies_do_not_touch, touches_on_edge_only and nothing_left.

Test: `mirror_test` `the_three_errors`; an intersect that leaves nothing is nothing_left too.
