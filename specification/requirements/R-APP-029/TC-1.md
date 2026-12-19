---
id: TC-1
title: Rename from Properties
verifies: [C1, C2, C3, C4, C5]
---

Qt Test, shell.

**Given** the project of R-APP-028 TC-1.

**When** Sketch 1 is selected in the model tree and "Holes" typed into the Name field followed by Enter; Part 1 is selected and "Lid" typed and the field left by a click in the view; Sketch 1 and Part 1 are both selected; Sketch 1 is opened, "Holes 2" typed into its Name field and Esc pressed; then "" typed and the field left; then undo is pressed after the sketch is finished.

**Then** the field reads "Sketch 1" and then shows "Holes" in the tree; Part 1 becomes "Lid"; with two selected no Name field shows; in the open sketch the field stands above "Constraints" and Esc keeps "Holes"; the empty name shows "A name can't be empty" and "Holes" stays; after undo the field of the selected part reads "Part 1"; the field is named "Name" for screen readers.
