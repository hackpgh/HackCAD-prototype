---
id: TC-7
title: Kinds that are not read
verifies: [C1, C11]
---

GoogleTest and Qt Test.

**Given** DXF files with hatches, a point, a dimension, a tilted circle, a mesh, a missing block and a solid, and SVG files with a clip path, a mask, a pattern, a marker, a dashed line, a picture, a dot, rules of a style sheet that are not understood, damaged paths and unknown colours.

**When** each is read beside an ordinary outline.

**Then** the solid is a filled shape, every other kind is named with its count, and the outline can be used; the panel says "not read as drawn: HATCH (2)"; a file that has nothing but a hatch is refused and names it.

Automated: core tests `Drawing.dxf_names_what_it_does_not_read`, `Drawing.dxf_solids_are_filled_shapes`, `Drawing.svg_names_what_it_does_not_read`, `Drawing.svg_damaged_paths_are_named`, `Drawing.svg_colours_are_compared_by_their_value`, `Drawing.svg_dots_are_the_ends_of_their_line` and `Drawing.svg_what_is_transparent_is_not_drawn`; shell test `viewport_artwork_test`, `whatADrawingLeavesOut`.
