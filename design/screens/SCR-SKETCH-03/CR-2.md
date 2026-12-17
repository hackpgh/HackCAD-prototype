---
id: SCR-SKETCH-03.CR-2
target: SCR-SKETCH-03
kind: correction
version: 0.8.18
date: 2026-12-17
issue: "#26"
summary: "as built (#26): a group is one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group, also for a chamfer; badges only while the shape is selected and no tool is on; colours after A and B; the refusal is said under the field; Own value offered beside Make equal; the panel above the rules"
pins: [definition@0.4.6]
from: 3f3ad32bfac4
to: 035055114185
---

## Clauses

@ E1 edit
~ Corner map | a small copy of the shape with one button per corner, showing its group letter and colour | click [-selects-]{+chooses+} the corner and [-opens-]{+offers+} Own [-value;-]{+value beside Make equal while its group has more than one corner;+} drag a button onto another group's letter to join that group
@ E6 edit
~ Corner badges in the canvas | the same letters as the [-map-]{+map, small discs just outside each corner, while the shape is selected and no tool is active+} | same clicks and drags as the map
@ S3 edit
~ state too large: the value does not fit its side → the [-field,-]{+field says "Too large: the corners take more than their side",+} the corners and the side are [-red-]{+red,+} [-with-]{+and+} "Largest that fits: 52.5" [-as-]{+is+} a button{+ under the field+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The right panel for a selected closed shape. It groups the corners, and gives each group a type and a value.
+The right panel for a selected closed shape. It groups the corners, and gives each group a type and a value. It stands in the Properties above the rules of the selection.
```
