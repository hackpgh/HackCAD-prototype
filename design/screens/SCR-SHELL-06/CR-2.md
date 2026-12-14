---
id: SCR-SHELL-06.CR-2
target: SCR-SHELL-06
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 6
summary: "as built (#6): Shift+Z for Zoom to fit, and what the View menu lists (I7)"
pins: [definition@0.3.0]
from: a8417dbb9d45
to: f5e83f7e1af5
---

## Clauses

@ I7 insert after I6
+ Shift+Z, or "Zoom to fit" in the "View" menu → frames the selection, or the whole model when nothing is selected; the menu also lists the seven views and "Perspective"

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-The sources give 1 to 7 for "front, top, right, iso…" and leave the rest open; the order 5 back, 6 bottom, 7 left is assumed. Mouse navigation is an open UX question (SRC-16#p35). SketchUp-style is assumed as the default, with Fusion-style as a setting.
+The sources give 1 to 7 for "front, top, right, iso…" and leave the rest open; the order 5 back, 6 bottom, 7 left is assumed. So is Shift+Z for "Zoom to fit": no source names a key for it. Mouse navigation is an open UX question (SRC-16#p35). SketchUp-style is assumed as the default, with Fusion-style as a setting.
```
