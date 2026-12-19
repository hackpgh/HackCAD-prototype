---
id: TC-1
title: Stepping between steps 3 and 4 centres each
verifies: [C1, C5, C7, C8]
---

Framework: Qt Test.

**Given** a new Woodworking project with a part of four steps: Sketch 1, Extrude 1 (a 20 × 10 × 3/4 in board), Sketch 2 on its top face near one end, Extrude 2 (a 2 × 2 × 1 in block joined there); the view, 1200 × 800 px, orbited by 30° and zoomed in so that the board's end with the block sits near the top edge.

**When** step 3 (Sketch 2) is clicked in the history bar, the rollback finishes, and then step 4 (Extrude 2) is clicked; the same is repeated with the arrow keys in the history bar, with Roll back to here, by selecting the step's row in the model tree, and by dragging the rollback bar to just after the step.

**Then** after each choice, once the rolled-back shape is drawn, the camera is moving no later than that picture, and when it stops, within 300 ms of the start, the centre of the on-screen rectangle of the step's area (Sketch 2's curves; the faces Extrude 2 changed) is within 2 px of the view's centre; azimuth, elevation and tilt equal those before within 0.01°, the projection is unchanged.

Test: `viewport_step_framing_test` `stepsThreeAndFourAreCentred`.
