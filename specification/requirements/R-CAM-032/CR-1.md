---
id: R-CAM-032.CR-1
target: R-CAM-032
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): reliefs from depth pictures and models as one smooth body, with its limits, its own PNG and TIFF readers, JPEG through the shell, and the note that a relief is not milled yet"
from: 735779c40e05
to: 5f758a602e93
---

## Clauses

@ meta.constrained_by
- [A-CAM-1, A-KERN-1, A-XCH-1]
+ [A-CAM-1, A-KERN-1, A-XCH-1, A-API-1]
@ meta.design
- [DLG-CAM-05.E1]
+ [DLG-CAM-05.E1, DLG-CAM-05.S5]
@ C1 edit
~ A-CAM-1 MUST make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by [-default.-]{+default, and a coarser one where the grid would have more than 1 048 576 places, which it tells.+}
@ C5 edit
~ A-CAM-1 MUST treat places without a surface as the [-base.-]{+base, which is the lowest place of the model seen from that side.+}
@ C8 insert after C7
+ A-CAM-1 MUST keep a relief as it is when the model that it was made from changes, and say so; it MUST refuse a model that is flat from the chosen side.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** the first gives a map that differs only at the gap; the second reports the hidden part under the cap.
+**Then** the first gives a map that differs only at the gap; the second reports the hidden part under the cap as a share of the surface, without the one it stands on.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The toolpath engine must make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default.
+- The toolpath engine must make a depth map from a body or an imported mesh by measuring its highest surface along a chosen direction on a grid of 0.1 mm by default, and a coarser one for a large model, which it tells.
 - The toolpath engine must scale the depth to the chosen maximum while the proportions in width and height are kept, and must offer true scale.
@@ -7,2 +7,3 @@
 - The toolpath engine must be able to save the depth map as a 16-bit PNG.
+- The toolpath engine must keep a relief as it is when its model changes, and must refuse a model that is flat from the chosen side.
 
```
