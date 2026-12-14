---
id: SCR-SHELL-06.CR-1
target: SCR-SHELL-06
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 4eca0d0cc0fc
to: a8417dbb9d45
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/cube.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 66 62" width="66" height="62" font-family="Helvetica,Arial,sans-serif" font-size="13">
+<path d="M6 46l12 12h44L46 46z" fill="#c3c9cf" stroke="#7b828a"/><path d="M46 6l16 10v42L46 46z" fill="#d9dde2" stroke="#7b828a"/><path d="M6 6h40v40H6z" fill="#dcebfb" stroke="#1f6fd0" stroke-width="2"/><g fill="#fff" stroke="#7b828a"><circle cx="6" cy="6" r="3.2"/><circle cx="46" cy="6" r="3.2"/><circle cx="46" cy="46" r="3.2"/><circle cx="6" cy="46" r="3.2"/></g><text x="26" y="30" text-anchor="middle" font-size="11" fill="#222">Bottom</text>
+</svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,59 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "router table top — HackCAD", id: "SCR-SHELL-06", device: .wide)
+
+ZStack(alignment: .topLeading) {
+  AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", hint: "Click a plane or a face to start") tools: {
+    ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
+  } left: {
+    Label("Model tree")
+    TabWidget(selection: "Parts") {
+      Tab("Parts") {
+        TreeWidget {
+          TreeWidgetItem("Table top", expanded: true) { ProcessChip(process: "cut")
+            TreeWidgetItem("Pocket: slots"); TreeWidgetItem("Hole: opening"); TreeWidgetItem("Holes: screws"); TreeWidgetItem("Engrave: fence scale"); TreeWidgetItem("Pocket: recess")
+          }
+        }
+      }
+      Tab("Sketches") { Label("") }
+    }
+    .frame(maxHeight: .infinity)
+    Label("Library")
+    ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
+  } viewport: {
+    ZStack(alignment: .topLeading) {
+      Image("SCR-SHELL-06/viewport.svg").resizable().frame(width: 904, height: 682).id("E5").ref("F-VIEW-1.AC2")
+      At(x: 356, y: 14) {
+        HStack(spacing: 8) { Text("Bottom (flipped on X)").bold().padding(5).background(.surface).border(.blue).cornerRadius(3).id("E4").ref("F-VIEW-1.AC3"); Callout(4) }
+      }
+      At(x: 716, y: 12) {
+        VStack(alignment: .trailing, spacing: 8) {
+          HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-06/cube.svg").resizable().frame(width: 78, height: 73).id("E1").ref("F-VIEW-1.AC1") }
+          HStack(spacing: 8) { Callout(2); PushButton("Orthographic").id("E2") }
+          HStack(spacing: 8) { Callout(3); PushButton("Shaded with edges ▾").id("E3").ref("F-VIEW-2.AC2") }
+        }
+        .frame(width: 176, alignment: .trailing)
+      }
+    }
+    .frame(maxWidth: .infinity, maxHeight: .infinity)
+  } right: {
+    Label("Properties")
+    Label("Select something to see its settings").padding(6)
+    Spacer()
+  } history: {
+    Step(label: "Stock: MDF"); Step(label: "Table top"); Step(label: "Slots"); Step(label: "Opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Recess"); RollbackBar()
+  }
+  .frame(height: 866)
+  At(x: 78, y: 24) {
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 9) {
+        MenuRow(name: "Realistic"); MenuRow(name: "Show print colours"); MenuRow(name: "Show materials", checked: true)
+      }
+      .frame(width: 150).id("E6").ref("F-VIEW-6.AC3")
+      Callout(6)
+    }
+    .padding(10).frame(width: 210).background(.surface).border(.separator).shadow(radius: 4)
+  }
+  .zIndex(20)
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,16 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<path d="M180 110h520v430H180z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.6"/>
+<g stroke="#8a7f69" stroke-width="1.2" stroke-dasharray="7 5" fill="none"><path d="M236 110v430M256 110v430M624 110v430M644 110v430"/></g>
+<g fill="#cfc3ac" stroke="#b3a78e" stroke-width="1"><path d="M300 150h280v14H300z" opacity=".55"/><path d="M300 150v14"/><path d="M320 150v8"/><path d="M340 150v8"/><path d="M360 150v8"/><path d="M380 150v8"/><path d="M400 150v14"/><path d="M420 150v8"/><path d="M440 150v8"/><path d="M460 150v8"/><path d="M480 150v8"/><path d="M500 150v14"/><path d="M520 150v8"/><path d="M540 150v8"/><path d="M560 150v8"/><path d="M580 150v8"/></g>
+<circle cx="440" cy="325" r="104" fill="#c9bb9d" stroke="#6b7278" stroke-width="1.5"/><circle cx="440" cy="325" r="22" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.5"/>
+<circle cx="384" cy="269" r="6" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/>
+<circle cx="384" cy="381" r="6" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/>
+<circle cx="496" cy="269" r="6" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/>
+<circle cx="496" cy="381" r="6" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/>
+<g font-weight="700" font-size="14" letter-spacing="1" fill="#1f6fd0" text-anchor="middle"><text x="440" y="98">BACK</text><text x="440" y="562">FRONT</text></g>
+<circle cx="486" cy="557" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="486" y="562" text-anchor="middle" font-size="13" fill="#fff" font-weight="700">5</text>
+<path d="M513 251l34-34h20" fill="none" stroke="#444"/>
+<rect x="562" y="206" width="56" height="22" rx="3" fill="#fff"/><text x="590" y="221.5" text-anchor="middle" fill="#222">&#8960; 7 in</text>
+<path d="M180 590h520M180 584v12M700 584v12" stroke="#444"/>
+<rect x="412" y="579" width="56" height="22" rx="3" fill="#fff"/><text x="440" y="594.5" text-anchor="middle" fill="#222">32 in</text>
+</svg>
\ No newline at end of file
```
