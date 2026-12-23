---
id: SCR-PRINT-01.CR-2
target: SCR-PRINT-01
kind: correction
version: pending
date: 2026-12-23
issue: "#49"
summary: "as built (#49): a filament dropped with Shift colours a face, the slot keys work in the Bodies list, the menu names a slot by number and material, a lost face's slot is no longer drawn and the Print tab names the body; the lists stand in the right panel for now"
pins: [definition@0.11.2]
from: f316ad801bdc
to: 259437cee06e
---

## Clauses

@ I2 edit
~ drag a [-filament-]{+filament's swatch+} from E2 onto a body [-or-]{+→ colours it, with Shift held onto a+} face → colours [-it;-]{+that face;+} the target is outlined while dragging
@ I3 edit
~ right-click a body in E3 or in the view → its menu shows the slots as swatches with their [-names-]{+number and material, "3 · PLA"+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The place where bodies become plates. It appears in 3D print projects, or once any body is marked for printing. The slicer is the next stop, so this tab only decides what the slicer cannot know: colour, orientation, quantity and grouping.
+
+As built (#49) the Filaments and Bodies lists stand one above the other in the panel on the right, where the mockup has the Bodies list on the left; the left panel keeps the model tree until the other parts of the tab (plates, orientation, packing) come. The Filaments list also shows a slot above the printer's when a body still uses it, so that it can be moved. A click on a swatch opens the colour picker; the material is a choice in the row. Colours have no names, so a slot is named by its number and material.
```
