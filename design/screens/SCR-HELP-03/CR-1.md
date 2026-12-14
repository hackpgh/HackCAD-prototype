---
id: SCR-HELP-03.CR-1
target: SCR-HELP-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 1658d33044fd
to: 379440080659
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,43 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "phone stand — HackCAD", id: "SCR-HELP-03", device: .wide)
+
+ZStack(alignment: .topLeading) {
+  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Unsaved changes", units: "mm · 0.01", hint: "Click a plane or a face to start") tools: {
+    ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
+  } left: {
+    Label("Model tree")
+    TabWidget(selection: "Parts") {
+      Tab("Parts") {
+        TreeWidget {
+          TreeWidgetItem("⚠ Stand", expanded: true) { ProcessChip(process: "print")
+            TreeWidgetItem("Sketch 1"); TreeWidgetItem("Extrude 1"); TreeWidgetItem("⚠ Fillet 1").foregroundStyle(.red)
+          }
+        }
+      }
+      Tab("Sketches") { Label("") }
+    }
+    .frame(maxHeight: .infinity)
+    Label("Library")
+    ListWidget { ListWidgetItem("Hardware") }
+  } viewport: {
+    Viewport(picture: "SCR-HELP-03/viewport.svg", cube: "shared/cube-iso.svg")
+  } right: {
+    Label("Properties")
+    Label("Select something to see its settings").padding(6)
+    Spacer()
+  } history: {
+    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1", state: "failed"); RollbackBar()
+  }
+  .frame(height: 866)
+  At(x: 270, y: 600) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 8) { Text("⚠ Fillet too large for this edge").font(.headline).foregroundStyle(.red).id("E1").ref("F-APP-4.AC2"); Callout(1); Spacer(); Text("Fillet 1").foregroundStyle(.secondary); ToolButton("✕") }
+      HStack(spacing: 8) { Text("The edge is 3 mm long and the radius is 2 mm").id("E2"); Callout(2) }
+      HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3").ref("F-APP-4.AC3"); Callout(3); PushButton("Edit fillet").id("E4"); Callout(4) }
+      HStack(spacing: 8) { Link("Suppress", destination: "#").id("E5"); Callout(5); Link("Details", destination: "#").padding(.leading, 10).id("E6"); Callout(6) }
+    }
+    .padding(12).frame(width: 420).background(.surface).border(.red, width: 2).cornerRadius(4).shadow(radius: 6)
+  }
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,11 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<polygon points="552.5,491.2 425.0,417.6 591.3,321.6 718.7,395.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="652.2,548.8 574.6,504.0 740.9,408.0 818.5,452.8" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="574.6,504.0 486.0,171.2 652.2,75.2 740.9,408.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="660.6,576.0 660.6,518.4 826.8,422.4 826.8,480.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="660.6,518.4 652.2,513.6 818.5,417.6 826.8,422.4" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="486.0,171.2 466.6,169.6 632.8,73.6 652.2,75.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="660.6,518.4 652.2,513.6 652.2,548.8 574.6,504.0 486.0,171.2 466.6,169.6 552.5,491.2 425.0,417.6 425.0,440.0 660.6,576.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polyline points="652.2,513.6 660.6,518.4" fill="none" stroke="#d92d20" stroke-width="5" stroke-linejoin="round" />
+<path d="M656.4 512.0L598.4 466.0" stroke="#d92d20" stroke-width="1.5"/><path d="M586.4 440.0l15 27h-30z" fill="#d92d20" stroke="#fff" stroke-width="1.5"/><text x="586.4" y="463.0" font-weight="600" text-anchor="middle" font-size="15" fill="#fff">!</text>
+</svg>
\ No newline at end of file
```
