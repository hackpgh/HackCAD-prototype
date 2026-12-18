---
id: TC-3
title: Positions follow
verifies: [C5]
---

GoogleTest.

**Given** a 600 × 500 mm top with a Ø38.1 hole and four holes on a Ø139.7 bolt circle centred on its edge.

**When** the large hole is moved by 20 mm in X.

**Then** the four holes move by 20 mm too and keep their angles.

Test: `hole_test` `positions_follow_a_round_edge`.
