---
id: TC-1
title: Bring into view on demand
verifies: [C1]
---

Framework: Qt Test.

**Given** the part of R-VIEW-017 TC-1, the view 1200 × 800 px, with Extrude 2 chosen and the view panned so that its changed faces are 100 px right of the view's centre (near the middle, as R-VIEW-017 C4 says).

**When** Shift+F is pressed; then two faces of the board are selected instead, the view panned away and View ▸ Bring into view chosen; then the selection is cleared and Shift+F pressed.

**Then** each time the centre of the rectangle of the area (Extrude 2's changed faces; the two faces; the whole model) comes to the view's centre within 2 px with the direction unchanged and the camera no closer; the View menu lists "Bring into view" right after "Zoom to fit" with the key Shift+F.

Test: `viewport_step_framing_test` `bringIntoViewOnDemand`.
