---
id: TC-1
title: Compass rose
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an SVG of 400 × 400 units without units, and a 12 × 18 in panel.

**When** it is dropped, and the width is set to 6 in.

**Then** at first it is 4.167 in wide; then 6.000 in in both directions (± 0.001), and its centre is the panel's centre; a circle in the file is still a circle.

Automated: core tests `Drawing.an_svg_without_units_has_96_to_the_inch` and `artwork.a_drawing_has_the_typed_width_and_is_in_the_middle_of_the_panel`; shell test `viewport_artwork_test`, `aDroppedDrawing`.
