---
id: TC-4
title: Show grid is kept for the member
verifies: [C6, C7, C8]
---

Framework: Qt Test.

**Given** the project of TC-1 with View ▸ Show grid checked.

**When** Show grid is chosen, the app is restarted, and another project is opened; then Show grid is chosen again.

**Then** after the first choice no grid is drawn and the status bar shows no grid step; after the restart in the other project the item is unchecked and no grid is drawn, and the project file has no grid setting; after the second choice the grid is drawn again.

Test: `viewport_grid_test` `turnedOffForTheMember`; the restart is a second window on the same member settings.
