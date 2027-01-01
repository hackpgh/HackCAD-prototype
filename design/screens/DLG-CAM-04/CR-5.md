---
id: DLG-CAM-04.CR-5
target: DLG-CAM-04
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the mockup of the air-cut step shows all its lines, with a test number as the file has it"
pins: [definition@0.12.4]
from: 0ffc09ace0e7
to: b634a7c947eb
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -13,2 +13,3 @@
   var isStopped: Bool = false
+  var height: Double = 590
   @ViewBuilder var content: some View
@@ -21,3 +22,3 @@
     }
-    .padding(14).frame(width: 420, height: 590).border(.separator)
+    .padding(14).frame(width: 420, height: height).border(.separator)
   }
@@ -122,3 +123,3 @@
     }
-    Page(step: "step 5 of 6", heading: "Air-cut test") {
+    Page(step: "step 5 of 6", heading: "Air-cut test", height: 1040) {
       HStack(alignment: .top, spacing: 8) {
@@ -129,4 +130,4 @@
           HStack(spacing: 8) { PushButton("Save test file"); PushButton("Open folder") }
-          Text("Saved as shapeoko-back-bench-AIRCUT-2.nc in G-code")
-          Text("Older test files in this folder: shapeoko-back-bench-AIRCUT-1.nc. Do not run them. HackCAD does not delete them.")
+          Text("Saved as shapeoko-back-bench-AIRCUT-8729.nc in G-code")
+          Text("Older test files in this folder: shapeoko-back-bench-AIRCUT-8032.nc. Do not run them. HackCAD does not delete them.")
         }
@@ -138,3 +139,3 @@
           Text("What happened?").bold()
-          HStack(spacing: 6) { Text("Number of the test that you ran"); LineEdit("2").frame(width: 56); Text("It is in the first line and the name of the file.").foregroundStyle(.secondary) }
+          HStack(spacing: 6) { Text("Number of the test that you ran"); LineEdit("8729").frame(width: 56); Text("It is in the first line and the name of the file.").foregroundStyle(.secondary) }
           CheckBox("It went much too far, so I stopped it")
```
