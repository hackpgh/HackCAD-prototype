---
id: SCR-CAM-01.CR-2
target: SCR-CAM-01
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
pins: [definition@0.12.3]
from: cf80533eec7c
to: 390234715996
---

## Clauses

@ E3 edit
~ Setup list | job's setups and operations | Setup A, Setup [-B;-]{+B, each with the side that is up and its flip;+} operations in running order with number, name, bit and state; drag to reorder where the order is [-safe-]{+safe; right-click for Move up, Move down, Turn off or Turn on, and Delete+}
@ E9 insert after E8
+ Job buttons | job | Change, New job and Delete below the setup list; with more than one job, a list of the jobs above the job line
@ S6 insert after S5
+ state machine missing: no library holds the job's machine → "This machine is not in your library. Choose another one in Job setup." below the job line
@ S7 insert after S6
+ state no operations: a job without an operation → one line below the setup list that says how operations are added
@ I5 insert after I4
+ A setup that is the only one of its job cannot be deleted; the reason is on hover

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -9,2 +9,21 @@
 } left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Table top").selected()
+  }
+  .frame(maxHeight: .infinity)
+} viewport: {
+  ZStack(alignment: .bottomLeading) {
+    ZStack { ZStack { ZStack { Viewport(picture: "SCR-CAM-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5") }.id("E6") }.id("E7")
+    VStack(alignment: .leading, spacing: 6) {
+      VStack(alignment: .leading, spacing: 8) {
+        Text("Export side as DXF")
+        Text("Export side as SVG")
+      }
+      .padding(8).frame(width: 136).background(.surface).border(.separator).id("E8").ref("F-CAM-1.AC6")
+      Callout(8)
+    }
+    .padding(.bottom, 242)
+  }
+} right: {
   HBoxLayout(spacing: 6) { Label("Job").bold(); Callout(2) }
@@ -26,28 +45,3 @@
   .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator).id("E3").ref("F-CAM-1.AC4")
-} viewport: {
-  ZStack(alignment: .bottomLeading) {
-    ZStack { ZStack { ZStack { Viewport(picture: "SCR-CAM-01/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5") }.id("E6") }.id("E7")
-    VStack(alignment: .leading, spacing: 6) {
-      VStack(alignment: .leading, spacing: 8) {
-        Text("Export side as DXF")
-        Text("Export side as SVG")
-      }
-      .padding(8).frame(width: 136).background(.surface).border(.separator).id("E8").ref("F-CAM-1.AC6")
-      Callout(8)
-    }
-    .padding(.bottom, 242)
-  }
-} right: {
-  Label("Properties")
-  VBoxLayout(spacing: 10) {
-    Text("Pocket · T-track slots").bold()
-    FormLayout {
-      FormRow("Depth:") { LineEdit("3/8 in") }
-    }
-    BitCard(picture: "SCR-CAM-06/bit-flat.svg", name: "1/4 in flat upcut", note: "drawer B3")
-    HBoxLayout(spacing: 6) { PushButton("Use this tool", default: true); PushButton("Choose another") }
-    Feeds(feed: "60 in/min", plunge: "20 in/min", chip: "0.0017 in")
-    Spacer()
-  }
-  .padding(6).frame(maxHeight: .infinity)
+  HBoxLayout(spacing: 4) { PushButton("Change"); PushButton("New job"); PushButton("Delete"); Spacer(); Callout(9) }.id("E9")
 } history: {
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The place where a job is built. The setup list on the left is the story of the job from first cut to last.
+The place where a job is built. The setup list stands in the properties panel, so that the model and its parts stay in reach on the left. It is the story of the job from first cut to last. Clicking the blank picks nothing: the part inside it can be selected as in the Model tab.
```
