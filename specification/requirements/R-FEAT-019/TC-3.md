---
id: TC-3
title: Tooltip
verifies: [C6]
---

Qt Test.

**Given** the Model toolbar.

**When** Mirror is hovered for 600 ms.

**Then** the help card names Mirror and says "Copy to the other side"; the description of Mirror is "Makes a matching copy on the other side".

Test: `picture_toolbar_test` `mirrorSaysWhatItDoes`.
