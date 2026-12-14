---
id: TC-4
title: Banner
verifies: [C9]
---

Qt Test.

**Given** a box with a 3 mm wall and Fillet 2 of 1 mm.

**When** the radius is set to 50 mm and then back to 1 mm.

**Then** the banner "Showing the last good model · Fillet 2 needs attention" appears after the first change, the model is still drawn, and the banner disappears after the second.
