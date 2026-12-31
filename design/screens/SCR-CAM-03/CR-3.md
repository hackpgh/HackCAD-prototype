---
id: SCR-CAM-03.CR-3
target: SCR-CAM-03
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the files for the machine with a dry run first, every reason with a button, what was not checked, and a setup sheet that prints; the setup of a machine stays with #97"
pins: [definition@0.12.4]
from: 9db3d0377f1f
to: e6e238aa48b3
---

## Clauses

@ I4 insert after I3
+ Post G-code above Close opens DLG-CAM-03; when something is in the way, that dialog says what

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -34,3 +34,3 @@
   Label("Simulation")
-  VBoxLayout(alignment: .leading, spacing: 10) {
+  VBoxLayout(alignment: .leading, spacing: 6) {
     HStack(alignment: .top, spacing: 6) {
@@ -74,2 +74,3 @@
     Spacer()
+    PushButton("Post G-code")
     PushButton("Close")
```
