---
id: TC-3
title: A step that cannot be built
verifies: [C4]
---

Qt Test.

**Given** Shell 1 is open with a wall of 50 mm in a 30 mm part.

**When** Back to latest is clicked and Cancel chosen; then again with Keep.

**Then** after Cancel the panel is still open; after Keep the step is red in the bar and the last good model is shown.
