---
id: SCR-CAM-06.CR-3
target: SCR-CAM-06
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): every cut from the top takes its sizes from the model, a drill of another size makes no path until the member accepts it, and the library knows the tip of a V-bit and the pitch of a tap"
pins: [definition@0.12.4]
from: 3b2338a55f68
to: ced57bd50c23
---

## Clauses

@ E3 edit
~ Bit editor | bit | "Shop name", "Drawer", "The bit is there", "Type", "Cut", the unit of the sizes, "Diameter", [-angle-]{+angle, corner radius, width of the tip (a V-bit)+} or [-corner-]{+pitch+} [-radius-]{+(a tap)+} where the type has one, "Cutting length", "Reach", "Shank", "Flutes", and for each material "Chip load", "Depth per pass" and "Spindle speed"; below them where the sizes and speeds come from and when that was read

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 **As built (#91).** HackCAD does not know which bits a space has. The starter set below the drawers holds bits whose makers publish their sizes and speeds, and it is never shown as owned; a bit moves up when somebody has found it in a drawer and added it. The tools of the job and the buttons stay in view below the lists, because in a long editor nobody would find them. What is typed for a bit and not saved is gone when another one is chosen.
+
+**As built (#93).** A V-bit has the width of its tip and a tap its pitch, because the depth of a fine line and the feed of a tap follow from them. A V-bit without a tip width counts as sharp, and the cut says so. The starter set has no drill, countersink or tap yet, and no speeds for taps: a member adds their own.
```
