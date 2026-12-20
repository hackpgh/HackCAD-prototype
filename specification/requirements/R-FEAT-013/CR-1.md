---
id: R-FEAT-013.CR-1
target: R-FEAT-013
kind: correction
version: 0.19.11
date: 2026-12-20
issue: "#41"
summary: "as built (#41): the shell's section is drawn in the panel and the 3D view is left as it was (SCR-MODEL-07 E5, I2, R-FEAT-013 C4, TC-4); a closed hollow ghost needs a selected body (S1); the thinnest place and a face that cannot lean are outlined in red with the core's reason (S2, S3); ribs lie along the longest side (R-FEAT-014 C2)"
from: bf624fce4da0
to: 3a9be34b0286
---

## Clauses

@ C4 edit
~ A-UI-1 MUST [-open-]{+show, in the Shell panel while it is open,+} a section through the middle of the body [-while Shell is open, show-]{+with+} the wall size in it, and [-restore-]{+leave+} the [-earlier-]{+3D+} view [-afterwards.-]{+as it was.+}

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,6 +8,6 @@
 
-**Given** a box seen in isometric view.
+**Given** a box seen from the top.
 
-**When** Shell is opened, 2 typed, and OK clicked.
+**When** Shell is opened, its top face picked, 2 kept as the wall, and OK clicked.
 
-**Then** while the tool is open a section with "2 mm" is shown; afterwards the isometric view without a section is back.
+**Then** while the tool is open the panel shows a section labelled "Wall 2 mm"; afterwards the tool is closed and the view is as it was.
```
