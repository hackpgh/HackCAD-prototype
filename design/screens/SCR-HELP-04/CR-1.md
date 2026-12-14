---
id: SCR-HELP-04.CR-1
target: SCR-HELP-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: d495d06b9b2b
to: dc1240cda709
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,55 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "phone stand — HackCAD", id: "SCR-HELP-04", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Saved", units: "mm · 0.01", selected: "1 region", hint: "Drag the arrow or type a distance, then press Enter") tools: {
+  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude", checked: true); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") { TreeWidget { TreeWidgetItem("Stand") { ProcessChip(process: "print", on: true) }.selected() } }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware") }
+} viewport: {
+  Viewport(picture: "SCR-HELP-04/viewport.svg", cube: "shared/cube-iso.svg")
+} right: {
+  VStack(alignment: .leading, spacing: 10) {
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(spacing: 8) { Text("Make a phone stand").font(.headline); Callout(1) }
+      HStack { Text("4 of 10"); Spacer(); Text("6 min left").foregroundStyle(.secondary) }
+      ProgressBar(value: 40, textVisible: false)
+    }
+    .frame(maxWidth: .infinity).id("E1").ref("F-APP-4.AC4")
+    HStack(alignment: .top, spacing: 8) {
+      VStack(alignment: .leading, spacing: 5) {
+        Text("Type 60 in Distance, then press Enter").bold()
+        Text("Why: 60 mm is wide enough to hold a phone steady").foregroundStyle(.secondary)
+      }
+      .id("E2")
+      Spacer()
+      Callout(2)
+    }
+    HStack(spacing: 8) { PushButton("Show me").id("E3"); Callout(3) }
+    HStack(spacing: 8) { HStack(spacing: 8) { PushButton("Back"); PushButton("Skip step") }.id("E4"); Callout(4) }
+    HStack(spacing: 8) { PushButton("Leave tutorial").id("E5"); Callout(5) }
+  }
+  .padding(8).frame(maxWidth: .infinity).background(.surface).border(.blue).cornerRadius(4)
+  Label("Extrude").bold()
+  VBoxLayout(spacing: 10) {
+    FormLayout {
+      FormRow("Profile:") { LineEdit("1 region") }
+      FormRow("Distance:") { LineEdit("60 mm").state(.focused).highlight(color: .blue) }
+      FormRow("Direction:") { ComboBox(items: ["One side", "Symmetric", "Two distances"], currentText: "One side") }
+      FormRow("Operation:") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "New body") }
+    }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Sketch 1"); Step(label: "Extrude 1 · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,12 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<polygon points="347.5,491.2 220.0,417.6 386.3,321.6 513.7,395.2" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="447.2,548.8 369.6,504.0 535.9,408.0 613.5,452.8" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="369.6,504.0 281.0,171.2 447.2,75.2 535.9,408.0" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="455.6,576.0 455.6,518.4 621.8,422.4 621.8,480.0" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="455.6,518.4 447.2,513.6 613.5,417.6 621.8,422.4" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="281.0,171.2 261.6,169.6 427.8,73.6 447.2,75.2" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="455.6,518.4 447.2,513.6 447.2,548.8 369.6,504.0 281.0,171.2 261.6,169.6 347.5,491.2 220.0,417.6 220.0,440.0 455.6,576.0" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" fill-opacity=".45" stroke-dasharray="6 4"/>
+<polygon points="455.6,518.4 447.2,513.6 447.2,548.8 369.6,504.0 281.0,171.2 261.6,169.6 347.5,491.2 220.0,417.6 220.0,440.0 455.6,576.0" fill="#cfe0f4" stroke="#1f6fd0" stroke-width="2.6" stroke-linejoin="round" />
+<path d="M455.6 547.2L599.7 464.0" stroke="#1f6fd0" stroke-width="4"/><polygon points="612.6,456.5 603.7,470.9 595.6,457.1" fill="#1f6fd0"/>
+<rect x="552" y="523" width="58" height="22" rx="3" fill="#fff"/><text x="581" y="538.5" text-anchor="middle" fill="#222">60 mm</text>
+</svg>
\ No newline at end of file
```
