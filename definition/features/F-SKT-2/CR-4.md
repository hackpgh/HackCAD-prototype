---
id: F-SKT-2.CR-4
target: F-SKT-2
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: a sketch pattern repeats in a row, a grid or a circle, as built"
from: 6aaa82fc3213
to: 36bf0f6e0152
---

## Clauses

@ C2 edit
~ Must: round a sketch corner, offset curves by a distance, trim and extend, mirror across a line, and repeat shapes in a [-linear-]{+row, a grid+} or{+ a+} circular pattern (SK-2).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**Change.** HackCAD draws the shapes makers use directly: lines, arcs, circles, rectangles from a corner or the centre, slots, polygons, ellipses and splines. Sizes can be typed while drawing. Corners can be rounded, outlines offset, stray pieces trimmed, and shapes mirrored or repeated. Mirrored, offset and patterned shapes keep following the original.
+**Change.** HackCAD draws the shapes makers use directly: lines, arcs, circles, rectangles from a corner or the centre, slots, polygons, ellipses and splines. Sizes can be typed while drawing. Corners can be rounded, outlines offset, stray pieces trimmed, and shapes mirrored, or repeated in a row, a grid or a circle. Mirrored, offset and patterned shapes keep following the original.
 
```
