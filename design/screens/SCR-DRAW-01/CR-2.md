---
id: SCR-DRAW-01.CR-2
target: SCR-DRAW-01
kind: correction
version: 0.16.11
date: 2026-12-22
issue: "#67"
summary: "as built (#67): R-DRW-001 TC-2 is made on Tabloid with a recess below, since on Letter the plate's views fit only at 1:8; SCR-DRAW-01 E2 lists sheets with their paper size and Delete sheet in a column beside the sheet, E7 also turns tangent edges and reference bodies on and off with the scales of the document's units, I3's hint; DLG-DRAW-01 S2 names the smallest scale of the units and offers Use <larger sheet>"
pins: [definition@0.11.1]
from: 5c8e0cf8b495
to: fdf54e9b3498
---

## Clauses

@ E2 edit
~ Sheet list | all sheets | {+a column on the left of the sheet: +}thumbnails with [-names;-]{+names and the paper size;+} "New sheet" at the [-end-]{+end; a sheet's menu has "Delete sheet"+}
@ E7 edit
~ Properties panel | the selected view, dimension or symbol | [-scale,-]{+scale from the scales of the document's units,+} hidden [-lines-]{+lines, tangent edges and reference bodies+} on or off, label, tolerance
@ I3 edit
~ drag a view → it snaps into line with the view it was projected from; Alt drags it [-freely-]{+freely; the hint bar says so while a view is chosen+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -60,2 +60,4 @@
       FormRow("Hidden lines:") { CheckBox("On", checked: true) }
+      FormRow("Tangent edges:") { CheckBox("On") }
+      FormRow("Reference bodies:") { CheckBox("On") }
       FormRow("Label:") { LineEdit("Ø22 H7") }
```
