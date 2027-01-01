---
id: R-FEAT-027.CR-3
target: R-FEAT-027
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
from: 2d45c6081666
to: a7513e338f06
---

## Clauses

@ C11 insert after C10
+ A-XCH-1 MUST name what else a file has and is not read as it is drawn, by kind and count, without refusing a drawing that has outlines; A-UI-1 MUST show it under the drawing's width.

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,15 @@
+---
+id: TC-7
+title: Kinds that are not read
+verifies: [C1, C11]
+---
+
+GoogleTest and Qt Test.
+
+**Given** DXF files with hatches, a point, a dimension, a tilted circle, a mesh, a missing block and a solid, and SVG files with a clip path, a mask, a pattern, a marker, a dashed line, a picture and a dot.
+
+**When** each is read beside an ordinary outline.
+
+**Then** the solid is a filled shape, every other kind is named with its count, and the outline can be used; the panel says "not read as drawn: HATCH (2)"; a file that has nothing but a hatch is refused and names it.
+
+Automated: core tests `Drawing.dxf_names_what_it_does_not_read`, `Drawing.dxf_solids_are_filled_shapes`, `Drawing.svg_names_what_it_does_not_read`, `Drawing.svg_dots_are_the_ends_of_their_line` and `Drawing.svg_what_is_transparent_is_not_drawn`; shell test `viewport_artwork_test`, `whatADrawingLeavesOut`.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**As built (#80).** A drawing may go on any face with Text or Engrave, and an SVG or DXF file that is dropped on a face starts Engrave with it. The file is read on another thread, so the window stays usable. What is left out: text (turn it into paths first; the panel counts it), pictures, clip paths, masks and patterns in SVG; hatches, solids and entities that stand at an angle to the drawing plane in DXF. A white shape over a black one in an SVG is not a hole. A DXF file without units is read in millimetres, which is assumed. Compressed SVG and binary DXF files are refused. An outline that crosses itself is refused when it is raised or sunk, with the reason.
+**As built (#80).** A drawing may go on any face with Text or Engrave, and an SVG or DXF file that is dropped on a face starts Engrave with it. The file is read on another thread, so the window stays usable. What is left out is named under the width. Text is counted (turn it into paths first). In SVG these are pictures, clip paths, masks, filters, patterns, markers and the gaps of dashed lines; in DXF hatches, points, dimensions, meshes, blocks that are not in the file and everything that stands at an angle to the drawing plane. `SOLID` and `TRACE` are read as filled shapes (#100). A shape that is fully transparent is not there. A white shape over a black one in an SVG is not a hole. A DXF file without units is read in millimetres, which is assumed. Compressed SVG and binary DXF files are refused. An outline that crosses itself is refused when it is raised or sunk, with the reason.
 
```
