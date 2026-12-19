---
id: TC-2
title: A step near the middle does not move the view
verifies: [C4]
---

Framework: Qt Test.

**Given** the part of TC-1, the view 1200 × 800 px, with Extrude 2's changed faces drawn with the centre of their rectangle 100 px right and 60 px above the view's centre (inside 180 × 120 px) and wholly inside the view less 60 px (7.5 % of 800) on every edge.

**When** Extrude 2 is clicked in the history bar; then the view is panned so that the centre is 200 px right of the view's centre, and Extrude 2 is clicked again after choosing Sketch 2.

**Then** after the first click the camera equals the camera before; after the second, the centre comes to the view's centre within 2 px.

Test: `viewport_step_framing_test` `nearTheMiddleStaysPut`.
