---
id: SCR-SHELL-03.CR-1
target: SCR-SHELL-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: a8859cc7f87b
to: 116f2b9661ea
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,62 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "bookshelf — HackCAD", id: "SCR-SHELL-03", device: .wide)
+
+ZStack(alignment: .topLeading) {
+  AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", hint: "Click a plane or a face to start") tools: {
+    ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
+  } left: {
+    Label("Model tree")
+    TabWidget(selection: "Parts") {
+      Tab("Parts") {
+        TreeWidget {
+          TreeWidgetItem("Side panel L") { ProcessChip(process: "cut") }
+          TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
+          TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut") }
+          TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
+          TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
+        }
+      }
+      Tab("Sketches") { Label("") }
+    }
+    .frame(maxHeight: .infinity)
+    Label("Library")
+    ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
+  } viewport: {
+    Viewport(picture: "SCR-SHELL-03/viewport.svg")
+  } right: {
+    Label("Properties")
+    Label("Select something to see its settings").padding(6)
+    Spacer()
+  } history: {
+    Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1"); RollbackBar()
+  }
+  .frame(height: 866)
+  At(x: 628, y: 24) {
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) { LineEdit("fi", placeholderText: "Search tools, parts, settings, help").state(.focused).frame(width: 468).id("E1").ref("F-TYPE-3.AC5"); Callout(1) }
+      VStack(alignment: .leading, spacing: 4) {
+        HStack(spacing: 8) { Text("Tools").font(.headline); Callout(2) }
+        VStack(alignment: .leading, spacing: 0) {
+          ResultRow(picture: "SCR-SHELL-05/tool-fillet.svg", name: "Fillet", line: "Round an edge", key: "F")
+          HStack(spacing: 8) { Text("Select an edge first").id("E3"); Callout(3) }.padding(.leading, 58).padding(.bottom, 5)
+        }
+        .frame(maxWidth: .infinity, alignment: .leading).border(.blue, width: 2).cornerRadius(3)
+        ResultRow(picture: "SCR-SHELL-05/tool-testfit.svg", name: "Test fit", line: "Check it fits", kind: "3D print")
+        ResultRow(picture: "SCR-SHELL-05/tool-fit.svg", name: "Fit (ISO 286)", line: "Set shaft and hole sizes", kind: "Machining")
+        Separator()
+        Text("Library").font(.headline)
+        HStack { Text("Finish nail, 2 in"); Spacer(); Text("Hardware").foregroundStyle(.secondary) }.padding(5)
+        Separator()
+        Text("Settings").font(.headline)
+        HStack { Text("Member profile folder"); Spacer(); Text("Files").foregroundStyle(.secondary) }.padding(5)
+        Separator()
+        Text("Help").font(.headline)
+        HStack { Text("Fillet: rounding an edge"); Spacer() }.padding(5)
+      }
+      .frame(width: 504).id("E2").ref("F-TYPE-1.AC4")
+    }
+    .padding(10).frame(width: 526).background(.surface).border(.separator).cornerRadius(4).shadow(radius: 8)
+  }
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<g stroke="#6b7278" stroke-width="1.3"><path d="M300 60h300v530H300z" fill="#eceae4"/><path d="M300 60h20v530h-20zM580 60h20v530h-20z" fill="#d8cdb8"/><path d="M320 60h260v16H320zM320 574h260v16H320zM320 400h260v14H320zM320 220h260v14H320z" fill="#d8cdb8"/></g>
+</svg>
\ No newline at end of file
```
