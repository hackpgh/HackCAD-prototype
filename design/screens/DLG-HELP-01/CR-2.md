---
id: DLG-HELP-01.CR-2
target: DLG-HELP-01
kind: revision
version: 0.4.9
date: 2026-12-14
issue: "#11"
summary: "as built (#11): the preview's system lines read as the report is posted (App, System, Graphics, Workspace under ### System); S7 server error state added"
pins: [definition@0.3.2]
from: 5e2c3de054de
to: c766b86e2667
---

## Clauses

@ S7 insert after S6
+ state server error: → "GitHub had a problem (‹status›). Your text is safe" with "Try again" and "Copy report"

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -13,6 +13,6 @@
     Text("I picked the short edge at the front of the lip and typed 2 mm. I expected a round edge. The fillet turned red and the edge stayed sharp.")
-    Separator()
-    Text("Version and build: HackCAD 0.1.0, build 214")
-    Text("System: Windows 11, 64-bit")
-    Text("Graphics card and driver: integrated graphics, driver 31.0.101")
+    Text("### System")
+    Text("App: 0.1.0 (build 214)")
+    Text("System: Windows 11, x86_64")
+    Text("Graphics: Intel(R) UHD Graphics, driver 31.0.101")
     Text("Workspace: Model")
```
