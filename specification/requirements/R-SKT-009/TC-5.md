---
id: TC-5
title: The second axis is longer
verifies: [C7]
---

Framework: GoogleTest, `SketchShapes.an_ellipse_by_its_full_axes`.

**Given** an empty sketch.

**When** an ellipse is drawn with its first axis 15 mm and its second 25 mm from the centre.

**Then** its long axis stands upright, its short half axis is 15 mm, and its sizes are still given in the order drawn: 30 and 50.
