---
id: TC-1
title: Plate with a hole
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a 100 × 60 rectangle with a Ø20 circle inside it.

**When** the regions are computed.

**Then** there are two, with areas 6000 − 100π = 5685.84 mm² (one hole) and 314.16 mm², each within 0.01.
