---
id: TC-1
title: Motor on a bracket
verifies: [C1, C2, C3, C4]
---

Qt Test.

**Given** a bracket with a Ø22 hole and four Ø3.4 holes on a 31 mm square, and a single Ø3.4 hole 20 mm away.

**When** a NEMA 17 is dragged near the square and dropped; Tab and Enter are pressed.

**Then** shaft and four holes match, not the single hole; the first proposal fits all five; Tab shows the part turned by 90°; Enter fixes it.
