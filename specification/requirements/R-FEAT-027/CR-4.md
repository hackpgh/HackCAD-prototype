---
id: R-FEAT-027.CR-4
target: R-FEAT-027
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: "as built (#100), second review: white is compared by value, several colours are named, style rules and damaged paths refuse a copper layer, a side that no hole meets is said"
from: a7513e338f06
to: 8ac4f6fac637
---

## Clauses

(none)

## Files

```diff
--- a/TC-7.md
+++ b/TC-7.md
@@ -8,3 +8,3 @@
 
-**Given** DXF files with hatches, a point, a dimension, a tilted circle, a mesh, a missing block and a solid, and SVG files with a clip path, a mask, a pattern, a marker, a dashed line, a picture and a dot.
+**Given** DXF files with hatches, a point, a dimension, a tilted circle, a mesh, a missing block and a solid, and SVG files with a clip path, a mask, a pattern, a marker, a dashed line, a picture, a dot, rules of a style sheet that are not understood, damaged paths and unknown colours.
 
@@ -14,2 +14,2 @@
 
-Automated: core tests `Drawing.dxf_names_what_it_does_not_read`, `Drawing.dxf_solids_are_filled_shapes`, `Drawing.svg_names_what_it_does_not_read`, `Drawing.svg_dots_are_the_ends_of_their_line` and `Drawing.svg_what_is_transparent_is_not_drawn`; shell test `viewport_artwork_test`, `whatADrawingLeavesOut`.
+Automated: core tests `Drawing.dxf_names_what_it_does_not_read`, `Drawing.dxf_solids_are_filled_shapes`, `Drawing.svg_names_what_it_does_not_read`, `Drawing.svg_damaged_paths_are_named`, `Drawing.svg_colours_are_compared_by_their_value`, `Drawing.svg_dots_are_the_ends_of_their_line` and `Drawing.svg_what_is_transparent_is_not_drawn`; shell test `viewport_artwork_test`, `whatADrawingLeavesOut`.
```
