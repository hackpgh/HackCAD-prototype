---
id: R-WOOD-008.CR-1
target: R-WOOD-008
kind: revision
version: pending
date: 2026-12-27
issue: "#77"
summary: "as built (#77): cabinet, drawers and panel from boards"
from: 668324fe066e
to: f1fb12f4fa52
---

## Clauses

@ C5 edit
~ A-EVAL-1 MUST let one panel's stock, [-size-]{+front+} [-offset-]{+edge+} or joint be changed on its own, and keep that change when the cabinet is resized.
@ C6 edit
~ A-UI-1 MUST list the five panels after OK, each with Edit joint and Edit panel, and highlight the panel of the row under the [-pointer.-]{+pointer; the list stands in the properties of every part of the cabinet.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Cabinet makes five panels from an outside size: two sides, a top, a bottom and a back. The sides are as deep and as high as the cabinet. The bottom sits in a dado and the top in a rabbet of the sides, each 1/4 in deep. The back, from 1/4 in plywood, sits in a groove 1/4 in deep, 1/4 in from the rear edge. For the mill stand, 21 wide, 26 deep and 27 high in 0.71 in birch plywood, this gives sides of 26 × 27, and a top and bottom 20.08 in long. Sizes can be formulas. After OK, a list shows the five panels; pointing at a row highlights the panel, and each has Edit joint and Edit panel. A panel changed on its own keeps its change when the cabinet is resized. Sizes that leave no room inside are refused.
+**Requirement.** Cabinet makes five panels from an outside size: two sides, a top, a bottom and a back. The sides are as deep and as high as the cabinet. The bottom sits in a dado and the top in a rabbet of the sides, each 1/4 in deep. The back, from 1/4 in plywood, sits in a groove 1/4 in deep, 1/4 in from the rear edge. For the mill stand, 21 wide, 26 deep and 27 high in 0.71 in birch plywood, this gives sides of 26 × 27, and a top and bottom 20.08 in long. Sizes can be formulas. After OK, and whenever a part of the cabinet is selected, a list in the properties shows the five panels; pointing at a row highlights the panel, and each has Edit joint and Edit panel. A panel can get another sheet, another joint, or a front edge that stands forward or back, and keeps its change when the cabinet is resized. Sizes that leave no room inside are refused.
 
@@ -4,2 +4,4 @@
 
+**As built (#77).** One step makes the cabinet: the part Left side carries it, the other four parts follow it, and the eight joints between them are ordinary steps of the tool Joinery, so Edit joint opens that tool. One Undo takes the whole cabinet away. The only size of a single panel that can be moved is its front edge; its length and height follow from the cabinet, or its joints would no longer meet. A cabinet needs a sheet as the project stock; the back takes the built-in 1/4 in plywood unless the project has its own. The panels are named by the sides seen from the front. If Left side is deleted, the other panels have nothing to follow and say so; Undo brings it back.
+
 **Verification.** GoogleTest for sizes, Qt Test for the list.
```
