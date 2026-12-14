---
id: DLG-SKETCH-01.CR-1
target: DLG-SKETCH-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 5c85a6b969cd
to: c6dd0877b156
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M270.0 74.0L495.2 204.0L315.0 308.0L89.9 178.0z" stroke="#6b7278" stroke-width="1.3" fill="#e6dcc6" stroke-linejoin="round"/><path d="M89.9 334.0L315.0 464.0L315.0 308.0L89.9 178.0z" stroke="#6b7278" stroke-width="1.3" fill="#d8cdb8" stroke-linejoin="round"/><path d="M495.2 360.0L315.0 464.0L315.0 308.0L495.2 204.0z" stroke="#6b7278" stroke-width="1.3" fill="#cbbfa6" stroke-linejoin="round"/><path d="M270.0 48.0L495.2 178.0L333.0 271.6L107.9 141.6z" stroke="#6b7278" stroke-width="1.3" fill="#eceae4" stroke-linejoin="round"/><path d="M107.9 167.6L333.0 297.6L333.0 271.6L107.9 141.6z" stroke="#6b7278" stroke-width="1.3" fill="#dedbd2" stroke-linejoin="round"/><path d="M495.2 204.0L333.0 297.6L333.0 271.6L495.2 178.0z" stroke="#6b7278" stroke-width="1.3" fill="#d2cec3" stroke-linejoin="round"/><path d="M107.9 167.6L333.0 297.6L315.0 308.0L89.9 178.0z" stroke="#1f6fd0" stroke-width="2" fill="#8db9ec" stroke-linejoin="round"/><path d="M76.4 237.8L346.6 393.8L346.6 237.8L76.4 81.8z" stroke="#1f6fd0" stroke-width="1.6" fill="#1f6fd0" stroke-linejoin="round" stroke-dasharray="6 3" fill-opacity=".16"/><circle cx="200.2004" cy="231.29999999999995" r="6" stroke="#1f6fd0" stroke-width="2.5" fill="#fff"/><path transform="translate(204.2004 235.29999999999995)" d="M0 0V17L4 13.5L7 20L10 18.7L7 12.3H12z" fill="#fff" stroke="#111" stroke-width="1.2"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/curved.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 130 150" width="130" height="150" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="130" height="150" fill="#ffffff"/><path d="M25 30V118a40 14 0 0 0 80 0V30z" stroke="#6b7278" stroke-width="1.3" fill="#9cc3ee" stroke-linejoin="round"/><ellipse cx="65" cy="30" rx="40" ry="14" fill="#c3dbf5" stroke="#6b7278" stroke-width="1.3"/><path d="M62 52L118 40V112L62 124z" stroke="#1f6fd0" stroke-width="1.5" fill="#1f6fd0" stroke-linejoin="round" stroke-dasharray="6 3" fill-opacity=".16"/><circle cx="86" cy="84" r="5" stroke="#1f6fd0" stroke-width="2.2" fill="#fff"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,51 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "mill stand — HackCAD", id: "DLG-SKETCH-01", device: .wide)
+
+SketchWindow(type: "Woodworking", tabs: ["Model", "Assembly", "Drawing", "CAM"], units: "in · 1/32") tools: {
+  HBoxLayout(spacing: 4) { ToolButton("Sketch", checked: true); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part") }
+} left: {
+  TreePanel(shelves: ["Lumber", "Sheet goods", "Hardware"]) {
+    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut", on: true) }.selected()
+    TreeWidgetItem("Drawers × 3") { ProcessChip(process: "cut") }
+    TreeWidgetItem("Mill tray") { ProcessChip(process: "cut") }
+  }
+} viewport: {
+  CanvasStage(picture: "DLG-SKETCH-01/canvas.svg", cube: "shared/cube-iso.svg") {
+    HStack(alignment: .top, spacing: 6) {
+      Popup(width: 270) {
+        HStack(spacing: 6) { Text("This face is too narrow to sketch on").bold().id("E1"); Callout(1) }
+        HStack(spacing: 6) {
+          VStack(spacing: 5) { PushButton("Front plane", default: true).state(.focused).frame(maxWidth: .infinity); PushButton("Top plane").frame(maxWidth: .infinity); PushButton("Right plane").frame(maxWidth: .infinity) }.frame(maxWidth: .infinity).id("E2")
+          Callout(2)
+        }
+        HStack(spacing: 6) { PushButton("Use this face anyway").frame(maxWidth: .infinity).id("E5"); Callout(5) }
+      }
+    }
+    .position(x: 366, y: 334)
+    OtherState(caption: "The same pop-over on a curved face", width: 430) {
+      HStack(alignment: .top, spacing: 8) {
+        Image("DLG-SKETCH-01/curved.svg").frame(width: 130, height: 150)
+        Popup(width: 270) {
+          Text("This face is curved").bold()
+          HStack(spacing: 6) { PushButton("Tangent plane here", default: true).state(.focused).frame(maxWidth: .infinity).id("E3"); Callout(3) }
+          HStack(spacing: 6) { PushButton("Projected sketch").frame(maxWidth: .infinity).id("E4"); Callout(4) }
+          PushButton("Front plane").frame(maxWidth: .infinity)
+          PushButton("Top plane").frame(maxWidth: .infinity)
+          PushButton("Right plane").frame(maxWidth: .infinity)
+        }
+      }
+    }
+    .position(x: 675, y: 552)
+  }
+} hint: {
+  Label("")
+} right: {
+  Label("Properties").bold()
+  Spacer()
+} history: {
+  Step(label: "Cabinet"); Step(label: "Drawers"); Step(label: "Mill tray"); RollbackBar()
+} status: {
+  Label("1 face selected")
+}
```
