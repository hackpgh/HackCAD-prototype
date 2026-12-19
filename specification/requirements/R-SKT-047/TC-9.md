---
id: TC-9
title: A box that holds no part keeps a selected sketch
verifies: [C8]
---

Framework: Qt Test.

**Given** a box with Sketch 2 on its side face and Sketch 3 on the Top plane, in the Model workspace, no sketch open, Sketch 2 selected in the model tree.

**When** a box is dragged with Shift held (R-VIEW-003.C6) within Sketch 2's label, then on empty space from right to left, then on empty space from left to right; then a box is dragged over the whole view; then, with no sketch selected, a box is dragged on empty space.

**Then** after each of the first three boxes Sketch 2 is still the one selected and drawn in place; the box over the whole view selects the parts it encloses and Sketch 2 is no longer selected or drawn; the last box leaves nothing selected.

Test: `viewport_sketch_place_test` `aBoxKeepsIt`.
