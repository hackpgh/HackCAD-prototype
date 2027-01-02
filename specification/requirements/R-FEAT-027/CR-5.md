---
id: R-FEAT-027.CR-5
target: R-FEAT-027
kind: revision
version: pending
date: 2027-01-02
issue: "#445"
summary: "as built (#445): what a DXF file hides and a style sheet in another file are named; !important has its priority in an SVG file"
from: 8ac4f6fac637
to: 79ec4aca6b1f
---

## Clauses

@ C11 edit
~ A-XCH-1 MUST name what else a file has and is not read as it is drawn, by kind and count, without refusing a drawing that has [-outlines;-]{+outlines, also what a DXF file hides and a style sheet in another file;+} A-UI-1 MUST show it under the drawing's width.

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: Hidden things and important styles
+verifies: [C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** DXF files with circles, a polyline and a hatch that are hidden by themselves, by a layer that is off or frozen, or on a paper layout; and SVG files with `!important` in rules and in a style, and with a style sheet in another file.
+
+**When** each is read beside an ordinary outline.
+
+**Then** the outline alone is drawn, and the hidden ones are named by kind and count with the place of the first; points of dimensions are not named; an important value wins over one that is not, and only for its own element; the style sheet in another file is named, but not when it stands in a comment.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,4 @@
 **As built (#80).** A drawing may go on any face with Text or Engrave, and an SVG or DXF file that is dropped on a face starts Engrave with it. The file is read on another thread, so the window stays usable. What is left out is named under the width. Text is counted (turn it into paths first). In SVG these are pictures, clip paths, masks, filters, patterns, markers and the gaps of dashed lines; in DXF hatches, points, dimensions, meshes, blocks that are not in the file and everything that stands at an angle to the drawing plane. `SOLID` and `TRACE` are read as filled shapes (#100). A shape that is fully transparent is not there. A white shape over a black one in an SVG is not a hole. A DXF file without units is read in millimetres, which is assumed. Compressed SVG and binary DXF files are refused. An outline that crosses itself is refused when it is raised or sunk, with the reason.
+
+**As built (#445).** What a DXF file hides is not drawn and is named as hidden: things on layers that are off or frozen, things that are hidden by themselves, and things on a paper layout. Points that belong to dimensions and hidden attributes of blocks are not worth a word and are not named. In an SVG file `!important` has its priority, and a style sheet in another file is named, as HackCAD does not open it.
 
```
