---
id: TC-8
title: A click where no part is keeps a selected sketch
verifies: [C8]
---

Framework: Qt Test.

**Given** a box with Sketch 2 on its side face and Sketch 3 on the Top plane, in the Model workspace, no sketch open.

**When** Sketch 2 is selected in the model tree and a point of the view where nothing is drawn is clicked, then Shift-clicked; Sketch 3 is added in the Sketches tab and the same point is clicked; Esc is pressed; Sketch 2 is selected and the box is clicked, then the empty point; Sketch 2 is selected in the model tree and then Sketch 3.

**Then** after each click on the empty point Sketch 2 is still the one selected, drawn in place with its label; with Sketch 3 added both stay selected and drawn; Esc leaves nothing selected and nothing drawn; the click on the box selects one item of it and Sketch 2 is no longer drawn, and the click on the empty point with no sketch selected leaves nothing selected; the model tree's choice leaves Sketch 3 alone drawn. The camera does not move.

Test: `viewport_sketch_place_test` `emptySpaceKeepsIt`.
