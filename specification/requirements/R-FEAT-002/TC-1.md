---
id: TC-1
title: Footprint, offset and symmetric
verifies: [C1, C2, C3, C8]
---

GoogleTest.

**Given** a 90 × 60 mm rectangle with 8 mm corners and body_h = 70.

**When** it is extruded by =body_h; then with a start offset of 2 mm; then Symmetric with 70 mm.

**Then** the volume is 374,154.335 mm³ (± 0.01) each time; Z runs from 0 to 70, 2 to 72 and −35 to 35. With body_h = 80 the first reaches Z 80.
