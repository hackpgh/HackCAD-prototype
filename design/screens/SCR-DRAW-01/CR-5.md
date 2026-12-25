---
id: SCR-DRAW-01.CR-5
target: SCR-DRAW-01
kind: correction
version: pending
date: 2026-12-25
issue: "#70"
summary: "as built (#70): the PDF options, the ways to them, and Qt's PDF writer"
pins: [definition@0.11.2]
from: 444a501bb0f8
to: 0b1c32145662
---

## Clauses

@ E4 edit
~ Toolbar | — | "Add view", "Section", "Detail", "Dimension", "Import model dims", "Hole table", "Fit", "Tolerance", "Finish symbol", "Note", "Cut list", [-"Export"-]{+"Export PDF"+}
@ I8 edit
~ D starts Dimension, and Esc takes back the last pick, then ends it; Delete removes the selected dimension or view, but not the last view of a sheet; the sections and details taken from a view go with it; Ctrl/Cmd+E [-exports-]{+opens the PDF options (DLG-EXPORT-03)+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -32,3 +32,3 @@
     ToolButton("Tolerance", checked: true)
-    ToolButton("Finish symbol"); ToolButton("Note"); ToolButton("Cut list"); ToolButton("Export")
+    ToolButton("Finish symbol"); ToolButton("Note"); ToolButton("Cut list"); ToolButton("Export PDF")
   }
```
