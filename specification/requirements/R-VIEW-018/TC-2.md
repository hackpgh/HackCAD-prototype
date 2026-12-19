---
id: TC-2
title: Zoom to fit frames a joining step
verifies: [C2]
---

Framework: Qt Test.

**Given** the part of R-VIEW-017 TC-1, the view 1200 × 800 px, the whole part in view.

**When** Extrude 2, which joined into Extrude 1's body, is chosen and Shift+Z pressed.

**Then** the camera frames Extrude 2's changed faces, filling 85 % of the view's smaller side within 2 px, and not the whole part.

Test: `viewport_step_framing_test` `zoomToFitTakesTheStep`.
