---
id: TC-4
title: Banner
verifies: [C9, C10]
---

Qt Test `rebuild_test.theBannerComesAndGoes` and `viewport_rebuild_test.theLastGoodModelStays`. A negative height stands in for a fillet that is too large until fillets exist.

**Given** Extrude 1, whose height is the parameter `height` = 10 mm.

**When** the parameter is set to -5 mm and then back to 10 mm.

**Then** the banner "Showing the last good model · Extrude 1 needs attention" appears after the first change with the reason and what to do, the model is still drawn, and the banner disappears after the second.
