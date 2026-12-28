---
id: TC-1
title: Pocket and insert of a star
verifies: [C1, C2, C3, C6]
---

GoogleTest.

**Given** a four-pointed star 6 in across on a 3/4 in walnut panel, with the bit set to 1/8 in, Standard and maple 1/8 in,
**when** the inlay is made,
**then** the pocket is 1/8 deep; its smallest inside radius is 1/16; every point of the insert's outline is 0.005 ± 0.0005 in inside the pocket's; the insert is 1/8 thick, from maple and marked cnc.

Automated: core tests `Inlay.a_star_gives_a_pocket_and_an_insert` and `InlayShape.a_star_gets_round_corners_and_an_even_gap`.
