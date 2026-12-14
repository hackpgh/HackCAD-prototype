---
id: SCR-SHELL-02.CR-1
target: SCR-SHELL-02
kind: revision
version: 0.3.1
date: 2026-12-14
summary: Mockup added
pins: [definition@0.3.0]
from: ca09b2a1bc0c
to: 8d0073e42793
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,44 @@
+import QtWidgets
+import "hackcad/shell"
+@Screen(title: "bookshelf — HackCAD", id: "SCR-SHELL-02", device: .wide)
+
+AppWindow(type: "Woodworking", selected: "2 parts selected", hint: "Type the dado depth, then press Enter", numbered: true) tools: {
+  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock")
+  ToolButton("Joinery", checked: true)
+  ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
+} left: {
+  HBoxLayout { Callout(5); Label("Model tree") }
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Side panel L") { ProcessChip(process: "wood") }
+        TreeWidgetItem("Side panel R") { ProcessChip(process: "wood") }
+        TreeWidgetItem("Shelf × 3") { ProcessChip(process: "wood") }.selected()
+        TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
+        TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .id("E5").frame(maxHeight: .infinity)
+  HBoxLayout { Callout(6); Label("Library") }
+  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }.id("E6")
+} viewport: {
+  Viewport(picture: "SCR-SHELL-02/viewport.svg", numbered: true)
+} right: {
+  HBoxLayout { Callout(9); Label("Properties") }
+  VBoxLayout(spacing: 10) {
+    StepCard(title: "Dado joint", done: ["1 Pick the side panel", "2 Pick the shelf"], now: "3 Set the depth")
+    FormLayout {
+      FormRow("Depth:") { LineEdit("1/4 in").state(.focused) }
+      FormRow("Width:") { LineEdit("23/32 in") }
+      FormRow("Fit:") { ComboBox(items: ["Snug", "Loose"], currentText: "Snug") }
+    }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity).id("E9")
+} history: {
+  Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1 · preview", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><g stroke="#7d8286" stroke-width="1.3"><path d="M300 60h300v530H300z" fill="#eceae4"/><path d="M300 60h20v530h-20zM580 60h20v530h-20z" fill="#d8cdb8"/><path d="M320 60h260v16H320zM320 574h260v16H320zM320 400h260v14H320z" fill="#d8cdb8"/></g><path d="M310 220h280v14H310z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="6 3"/><g stroke="#444" fill="none"><path d="M640 234v166M634 234h12M634 400h12"/></g><g fill="#fff"><rect x="650" y="305" width="66" height="22" rx="3"/></g><text x="658" y="321" fill="#222">11 1/4 in</text><g><circle cx="34" cy="32" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="34" y="37" text-anchor="middle" fill="#fff" font-weight="700">7</text></g></svg>
\ No newline at end of file
```
