---
id: SCR-LIB-01.CR-1
target: SCR-LIB-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 2338ba0fd8fb
to: dcb991b79cab
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/compact.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="112" height="72" fill="#f1f3f5"/><circle cx="56" cy="36" r="24" fill="#d4d9de" stroke="#6b7278" stroke-width="1.6"/><circle cx="56" cy="36" r="8" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="65.0" cy="51.6" r="2.4" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="38.0" cy="36.0" r="2.4" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="65.0" cy="20.4" r="2.4" fill="#fff" stroke="#6b7278" stroke-width="1.6"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/insert.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="112" height="72" fill="#f1f3f5"/><rect x="18" y="8" width="76" height="56" rx="6" fill="#d4d9de" stroke="#6b7278" stroke-width="1.6"/><circle cx="56" cy="36" r="10" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="26" cy="16" r="2.4" fill="#fff" stroke="#6b7278"/><circle cx="26" cy="56" r="2.4" fill="#fff" stroke="#6b7278"/><circle cx="86" cy="16" r="2.4" fill="#fff" stroke="#6b7278"/><circle cx="86" cy="56" r="2.4" fill="#fff" stroke="#6b7278"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,60 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "router-table-top — HackCAD", id: "SCR-LIB-01", device: .wide)
+
+AppWindow(type: "Woodworking", hint: "Drag a part into the viewport or onto a face") tools: {
+  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Engrave"); ToolButton("Pattern")
+  ToolButton("Insert part", checked: true)
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") { TreeWidget { TreeWidgetItem("Table top") { ProcessChip(process: "cut") } } }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(height: 120)
+  Label("Library")
+  HStack(spacing: 4) { LineEdit("router base").state(.focused).frame(width: 212).id("E1"); Callout(1) }
+  HStack(spacing: 4) { HStack(spacing: 4) { PushButton("My library", checked: true); PushButton("Space", checked: true); PushButton("Built-in", checked: true) }.id("E8"); Callout(8) }
+  HStack(alignment: .top, spacing: 4) {
+    TreeWidget {
+      TreeWidgetItem("Lumber")
+      TreeWidgetItem("Sheet goods")
+      TreeWidgetItem("Hardware", expanded: true) { TreeWidgetItem("Router bases").selected() }
+      TreeWidgetItem("All shelves")
+    }
+    .frame(width: 212).id("E2")
+    Callout(2)
+  }
+  VStack(alignment: .leading, spacing: 5) {
+    HStack(spacing: 4) { LibCard(picture: "SCR-LIB-01/round.svg", name: "Round base, 4 holes", size: "6 in", selected: true, width: 212).id("E3"); Callout(3) }
+    LibCard(picture: "SCR-LIB-01/compact.svg", name: "Round base, 3 holes", size: "4 in", width: 212)
+    LibCard(picture: "SCR-LIB-01/insert.svg", name: "Insert plate", size: "11 3/4 × 9 1/4 in", width: 212)
+  }
+  HStack(spacing: 4) { PushButton("Measure from my plate").id("E7"); Callout(7) }
+  Spacer()
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-LIB-01/viewport.svg", cube: "shared/cube-iso.svg")
+    At(x: 8, y: 268) { Popup(width: 330, edge: .blue) {
+      VStack(alignment: .leading, spacing: 9) {
+        HStack(spacing: 8) { Text("Round base, 4 holes").font(.headline); Spacer(); Callout(4) }
+        Image("SCR-LIB-01/round.svg").resizable().frame(width: 180, height: 116)
+        HStack(spacing: 8) { Label("Size:").frame(width: 70); ComboBox(items: ["6 in", "6 1/2 in"], currentText: "6 in").frame(width: 130) }
+        HStack(spacing: 8) { Label("Bolt circle:").frame(width: 70); LineEdit("5 1/2 in").frame(width: 130) }
+        HStack(spacing: 8) { Label("Insert as:").frame(width: 70); SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 220) }
+        HStack(spacing: 4) { Text("Dimensions from"); Link("maker's datasheet", destination: "#") }
+        HStack(spacing: 6) { Text("Check against the maker's datasheet before you cut.").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
+        Divider()
+        HStack(spacing: 8) { HStack(spacing: 8) { Text("Shared by Ana"); PushButton("Suggest change") }.id("E6"); Callout(6) }
+      }
+      .frame(width: 310).id("E4")
+    } }
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout { Text("Select something to see its settings").foregroundStyle(.secondary); Spacer() }.padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: MDF"); Step(label: "Cut: Table top"); Step(label: "Pocket: slots"); Step(label: "Hole: opening")
+  RollbackBar()
+}
--- /dev/null
+++ b/round.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="112" height="72" fill="#f1f3f5"/><circle cx="56" cy="36" r="30" fill="#d4d9de" stroke="#6b7278" stroke-width="1.6"/><circle cx="56" cy="36" r="8" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="73.7" cy="53.7" r="2.6" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="38.3" cy="53.7" r="2.6" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="38.3" cy="18.3" r="2.6" fill="#fff" stroke="#6b7278" stroke-width="1.6"/><circle cx="73.7" cy="18.3" r="2.6" fill="#fff" stroke="#6b7278" stroke-width="1.6"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M832.6 362.0L583.1 506.0L583.1 488.0L832.6 344.0z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M250.6 314.0L583.1 506.0L583.1 488.0L250.6 296.0z" fill="#cbbfa7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M500.0 152.0L832.6 344.0L583.1 488.0L250.6 296.0z" fill="#e6ddca" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M448.0 182.0L780.6 374.0L772.8 378.5L440.2 186.5z" fill="#b7a98c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M448.0 182.0L780.6 374.0L780.6 378.8L448.0 186.8z" fill="#a39474" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M780.6 374.0L772.8 378.5L772.8 383.3L780.6 378.8z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M302.5 266.0L635.1 458.0L627.3 462.5L294.8 270.5z" fill="#b7a98c" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M302.5 266.0L635.1 458.0L635.1 462.8L302.5 270.8z" fill="#a39474" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M635.1 458.0L627.3 462.5L627.3 467.3L635.1 462.8z" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M547.8 328.4L545.8 329.4L543.6 330.1L541.2 330.6L538.7 330.9L536.1 330.9L533.6 330.6L531.2 330.1L529.0 329.4L527.0 328.4L525.4 327.3L524.1 326.0L523.2 324.6L522.8 323.1L522.8 321.7L523.2 320.2L524.1 318.8L525.4 317.5L527.0 316.4L529.0 315.4L531.2 314.7L533.6 314.2L536.1 313.9L538.7 313.9L541.2 314.2L543.6 314.7L545.8 315.4L547.8 316.4L549.5 317.5L550.7 318.8L551.6 320.2L552.1 321.7L552.1 323.1L551.6 324.6L550.7 326.0L549.5 327.3z" fill="#6f634b" stroke="#4d5358" stroke-width="1.3" stroke-linejoin="round" /></svg>
\ No newline at end of file
```
