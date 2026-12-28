---
id: TC-2
title: Place it like a shape
verifies: [C3, C10]
---

Framework: GoogleTest.

**Given** the parameter label_h = 6, and a text START with its anchor at its centre and =label_h as its height.

**When** the anchor is dimensioned 20 from the left edge, the text is turned by 90°, and label_h becomes 8.

**Then** the anchor is at 20, the letters run upwards, and they are 8 high.

Automated: core test `SketchText.it_is_one_item_that_dimensions_and_parameters_move_turn_and_resize`; shell test `viewport_sketch_text_test`, `itsHeightIsAParameter` and `itIsPickedDraggedAndRemoved`.
