---
id: TC-5
title: Less motion, the member's own move, hover and the Split view
verifies: [C7, C9, C10]
---

Framework: Qt Test.

**Given** the part of TC-1, the view turned so that Extrude 2 is off to the left.

**When** (a) less motion is asked for and Extrude 2 is chosen; (b) with motion, Extrude 2 is chosen and, 50 ms into the move, the member scrolls to zoom; (c) Sketch 2 is hovered for one second; (d) the Split view is opened and Sketch 2 is clicked, which changes only its left side.

**Then** in (a) the next picture already has the camera of the end of the move; in (b) the move stops at the camera it had when the scroll began, and the scroll goes on from there; in (c) and (d) the camera does not change.

Test: `viewport_step_framing_test` `lessMotionMemberMoveHoverSplit`.
