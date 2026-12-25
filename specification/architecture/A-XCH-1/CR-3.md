---
id: A-XCH-1.CR-3
target: A-XCH-1
kind: correction
version: pending
date: 2026-12-25
issue: "#70"
summary: "as built (#70): the PDF options, the ways to them, and Qt's PDF writer"
from: bc955c8da8fb
to: 4aa4a257dbc7
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-It writes STL, 3MF with colours and plates (through lib3mf), STEP, DXF (R12 and 2000), SVG, PDF and CSV; it reads STEP, meshes (STL, OBJ, 3MF) as reference bodies, and SVG and DXF as sketch geometry. HackCAD has its own DXF, SVG and PDF writers so that arcs stay arcs, sizes are true, and layers and colours follow the operation. The 0.01 mm limit on scale is assumed.
+It writes STL, 3MF with colours and plates (through lib3mf), STEP, DXF (R12 and 2000), SVG, PDF and CSV; it reads STEP, meshes (STL, OBJ, 3MF) as reference bodies, and SVG and DXF as sketch geometry. HackCAD has its own DXF and SVG writers so that arcs stay arcs, sizes are true, and layers and colours follow the operation. A PDF is written by Qt's PDF writer in the shell, from the same drawing code as the sheet on the screen: it embeds the fonts and keeps lines as lines. HackCAD then takes out the time of writing, so that the same sheets give the same bytes on a computer with the same fonts, and adds the wish to print at actual size, which Qt cannot. The 0.01 mm limit on scale is assumed.
 
```
