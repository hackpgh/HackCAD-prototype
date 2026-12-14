---
id: TC-3
title: The left pane is for looking
verifies: [C6, C8]
---

Qt Test.

**Given** Split view at Shell 1.

**When** the distance between two faces is measured on the left, a drag on a face of the left pane is tried, and a wall face is clicked.

**Then** the measured value equals the wall; the drag turns or does nothing but makes no step; the click opens Shell 1 with the banner "Editing step 4 of 7 · Shell 1".
