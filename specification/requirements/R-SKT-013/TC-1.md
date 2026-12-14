---
id: TC-1
title: A 6 mm rim inside a plate
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a 200 × 190 rectangle with 30 mm top corners and 10 mm bottom corners.

**When** it is offset by −6, and then the plate's width changes to 220.

**Then** the inner outline is 188 × 178 with radii 24 and 4, and afterwards 208 × 178; there is one Offset dimension of 6 inward.
