---
id: TC-8
title: A sideways two-finger drag pans
verifies: [C3, C17]
---

Qt Test, shell.

**Given** a 100 mm box with one corner under the pointer, in front view, in SketchUp style and then in Fusion style.

**When** a two-finger gesture is sent (scroll phases begin, update, end, then momentum) whose first update is 20 px sideways and 5 px up, followed by updates of 10 px up and 10 px sideways and momentum; then one whose first update is 20 px up and 5 px sideways, followed by sideways updates.

**Then** the first gesture pans the view the whole way, following both directions, with no zoom and no turn, the corner moving with the fingers within 1 px; the second zooms the whole way with the corner under the pointer within 1 px and does not pan.
