---
id: SCR-SHELL-04.CR-6
target: SCR-SHELL-04
kind: correction
version: 0.16.1
date: 2026-12-20
issue: "#48"
summary: "as built (#48): printer profiles in layers (shipped, space, member), the gap message 'No printer is chosen', the bed check of every body in the status bar of 3D print projects, Orient to come, five clearance rows in the picker"
pins: [definition@0.11.0]
from: 44eb8cd5aedd
to: 4825fc619f4c
---

## Clauses

@ E5 replace
- Printer and bed check | the chosen printer profile | such as "Prusa MK4 · fits"; only in projects with a printer
+ Printer and bed check | the bed check of the project's printer (SCR-PRINT-01.E6) | "fits the Prusa MK4 (250 × 210)" in green with a check mark, "Baseplate is 44 mm too wide" in red with a warning sign and the buttons "Split for printing" and "Orient", or "Pick a printer to check the bed"; clicking the text opens DLG-PRINT-01; only in 3D print projects, on the Model and Print tabs

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,3 +22,3 @@
     Separator()
-    HStack(spacing: 8) { Label("Prusa MK4 · fits").id("E5"); Callout(5) }
+    HStack(spacing: 8) { Label("✓ fits the Prusa MK4 (250 × 210)").foregroundStyle(.green).id("E5"); Callout(5) }
   }
```
