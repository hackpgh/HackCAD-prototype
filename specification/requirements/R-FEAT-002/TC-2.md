---
id: TC-2
title: Taper
verifies: [C4, C6]
---

GoogleTest.

**Given** a 40 × 40 mm square.

**When** it is extruded 20 mm with a taper of 3°, and 20 mm with 45°.

**Then** the top is 37.904 mm wide and the volume 30,352.248 mm³ (± 0.01). The second is refused with code taper_closes and the value 20 mm.
