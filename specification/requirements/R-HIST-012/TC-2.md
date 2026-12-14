---
id: TC-2
title: Split view
verifies: [C3, C4, C5, C7]
---

Qt Test.

**Given** the same part.

**When** step 4 is selected and V pressed; the right pane is turned by 30°; step 5 is clicked; the cameras are unlinked and the right pane turned again; V is pressed.

**Then** the left pane shows step 4 with orange faces and turns by 30° too; then it shows step 5; after unlinking it stays still; at the end there is one view and the history is not rolled back.
