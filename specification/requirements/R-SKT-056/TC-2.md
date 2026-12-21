---
id: TC-2
title: Setting and resetting by each route
verifies: [C3, C4, C7, C9]
---

Framework: Qt Test.

**Given** an open sketch with a 100 × 60 mm rectangle whose corner is at 10, 5.

**When** Set origin here is chosen on the corner, then on an empty place near a grid crossing, then Set origin… is used with 10 and 5, with the word abc and with the formula width / 2, and then Reset origin is chosen on the mark and Reset in the dialog.

**Then** each takes effect at once with the mark and the letter O there and a smaller cross at the plane's 0,0, the empty place takes the nearest grid crossing, abc is refused with a reason under the field and the origin does not change, the formula is taken, and both resets bring back the plane's 0,0 and the plain mark; Set origin here is disabled with a reason on the origin itself and from the side, a line has no entry for the origin, and Esc and a click elsewhere leave the origin as it was.
