---
id: SCR-HELP-01.CR-1
target: SCR-HELP-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 2285b4cb70e7
to: 7c81a3b4a6bd
---

## Clauses

@ E2 edit
~ Choice buttons inside the bar | the active tool | such as "Select the matching one too?" or "Show all · [-Dimensions-]{+Show+} [-only-]{+dimensions+} · [-None"-]{+Show none"+} in a sketch

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,47 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "phone stand — HackCAD", id: "SCR-HELP-01", device: .wide)
+
+ZStack(alignment: .topLeading) {
+  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Unsaved changes", units: "mm · 0.01", selected: "1 edge") tools: {
+    ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet", checked: true); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
+  } left: {
+    Label("Model tree")
+    TabWidget(selection: "Parts") {
+      Tab("Parts") { TreeWidget { TreeWidgetItem("Stand") { ProcessChip(process: "print", on: true) }.selected() } }
+      Tab("Sketches") { Label("") }
+    }
+    .frame(maxHeight: .infinity)
+    Label("Library")
+    ListWidget { ListWidgetItem("Hardware") }
+  } viewport: {
+    Viewport(picture: "SCR-HELP-01/viewport.svg", cube: "shared/cube-iso.svg")
+  } right: {
+    Label("Fillet").bold()
+    VBoxLayout(spacing: 10) {
+      FormLayout { FormRow("Radius:") { LineEdit("2 mm").state(.focused) } }
+      Spacer()
+      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+    }
+    .padding(6).frame(maxHeight: .infinity)
+  } history: {
+    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1", state: "failed"); Step(label: "Fillet 2 · preview", state: "active"); RollbackBar()
+  }
+  .frame(height: 866)
+  At(x: 258, y: 736) {
+    VStack(alignment: .leading, spacing: 6) {
+      HStack(spacing: 8) {
+        HStack(spacing: 8) { Text("⚠ Fillet too large for this edge").bold().foregroundStyle(.red); PushButton("Show") }.id("E3").ref("F-APP-4.AC1"); Callout(3)
+      }
+      Separator()
+      HStack(spacing: 8) {
+        Text("Click an edge to round it · F").id("E1").ref("F-APP-4.AC1"); Callout(1)
+        Link("Why", destination: "#").id("E4"); Callout(4)
+        Spacer()
+        PushButton("Select the matching one too?").id("E2"); Callout(2)
+      }
+    }
+    .padding(8).frame(width: 902).background(.surface).border(.separator)
+  }
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,13 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<polygon points="347.5,491.2 220.0,417.6 386.3,321.6 513.7,395.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="447.2,548.8 369.6,504.0 535.9,408.0 613.5,452.8" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="369.6,504.0 281.0,171.2 447.2,75.2 535.9,408.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="455.6,576.0 455.6,518.4 621.8,422.4 621.8,480.0" fill="#7fb0e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="455.6,518.4 447.2,513.6 613.5,417.6 621.8,422.4" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="281.0,171.2 261.6,169.6 427.8,73.6 447.2,75.2" fill="#b5d5f7" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polygon points="455.6,518.4 447.2,513.6 447.2,548.8 369.6,504.0 281.0,171.2 261.6,169.6 347.5,491.2 220.0,417.6 220.0,440.0 455.6,576.0" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" />
+<polyline points="281.0,171.2 447.2,75.2" fill="none" stroke="#1f6fd0" stroke-width="4" stroke-linejoin="round" />
+<polyline points="261.6,169.6 427.8,73.6" fill="none" stroke="#5c9be0" stroke-width="1.8" stroke-linejoin="round" />
+<rect x="228" y="62" width="52" height="22" rx="3" fill="#fff"/><text x="254" y="77.5" text-anchor="middle" fill="#222">2 mm</text>
+<path d="M364.1 123.2l-84 -46" stroke="#444"/>
+</svg>
\ No newline at end of file
```
