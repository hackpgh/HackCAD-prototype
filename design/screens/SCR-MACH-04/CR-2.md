---
id: SCR-MACH-04.CR-2
target: SCR-MACH-04
kind: correction
version: pending
date: 2026-12-28
issue: "#87"
summary: "as built (#87): the tools Finish symbol and Tolerance on a sheet, another finish value, Remove mark, and repairs of lost faces and datums"
pins: [definition@0.12.3]
from: 09ddd7f01f57
to: b038a5624902
---

## Clauses

@ E1 edit
~ Finish | — | "Ra 0.8", "Ra 1.6", "Ra 3.2", "Ra 6.3" with "smooth as ground" to "visible tool [-marks"-]{+marks", and "Another value" with a field for Ra in µm; Ra 3.2 is chosen at first+}
@ E2 replace
- Faces list | marked faces | name and finish; hover highlights
+ Faces list | marked faces | name and finish, with "Remove mark" below for the chosen one; hover highlights; empty it says "No face is marked yet. Click the faces in the model that a machine will cut to size."; a mark whose face is gone or changed stays in the list and says so
@ I1 replace
- entry: select faces ▸ "Mark as machined"
+ entry: select faces ▸ "Mark as machined", or start the tool and click the faces; OK marks them with the finish
@ I3 edit
~ "Show machined faces" in the view menu → tint on or [-off-]{+off; on at first+}
@ I4 insert after I3
+ choose a marked face in the list → the finish shows its own and changes it
@ I5 insert after I4
+ marks to check are said in the status bar, "1 machined face to check"; a click there opens the list

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -37,2 +37,3 @@
       RadioButton("Ra 6.3  ·  visible tool marks")
+      HStack(spacing: 6) { RadioButton("Another value"); LineEdit("3.2 µm").disabled() }
     }
@@ -44,2 +45,3 @@
     .background(.surface).border(.separator).id("E2")
+    HBoxLayout { PushButton("Remove mark"); Spacer() }
     Spacer()
```
