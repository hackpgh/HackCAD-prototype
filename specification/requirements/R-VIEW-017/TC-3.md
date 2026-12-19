---
id: TC-3
title: Back out for a large step, never in for a small one
verifies: [C6]
---

Framework: Qt Test.

**Given** the part of TC-1, the view 1200 × 800 px; (a) zoomed in so far that Extrude 1's board is three times as wide as the view; (b) zoomed out so far that the block of Extrude 2 is 10 px wide, off to one side.

**When** (a) Extrude 1 is chosen; (b) Extrude 2 is chosen.

**Then** in (a) the camera's height grows until the board's rectangle lies inside the view less 60 px on every edge, touching that margin within 2 px on its tightest side, and its centre is at the view's centre within 2 px; in (b) the block's centre comes to the view's centre within 2 px and the camera's height equals that before within 0.1 %.

Test: `viewport_step_framing_test` `outForLargeNeverInForSmall`.
