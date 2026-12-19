---
id: TC-1
title: Select a sketch from the tree and the Sketches tab
verifies: [C1, C7, C8]
---

Framework: Qt Test.

**Given** a 100 × 60 × 40 mm box with Sketch 2, a 30 mm circle on its 100 × 40 side face, and Sketch 3 on the Top plane, in the Model workspace with nothing selected.

**When** Sketch 2's row in the model tree is clicked, then Sketch 3's card in the Sketches tab is Shift-clicked, Shift-clicked again and once more, then Esc is pressed; then Sketch 2 is clicked and empty space is clicked; then Sketch 2 is clicked and double-clicked.

**Then** the selection holds Sketch 2, then Sketch 2 and Sketch 3, each drawn in place and marked in both lists, then Sketch 2 alone, then both again, then nothing; then Sketch 2, which stays selected and drawn after the click on empty space; then Sketch 2 opens and is no longer drawn in place. The camera is the same after each click as before it.
