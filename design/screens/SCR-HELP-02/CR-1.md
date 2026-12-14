---
id: SCR-HELP-02.CR-1
target: SCR-HELP-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 39f9a04614fb
to: 8cc4c4326fc5
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,49 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "bookshelf — HackCAD", id: "SCR-HELP-02", device: .wide)
+
+AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", selected: "1 part selected", hint: "Click the shelf") tools: {
+  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery", checked: true); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Side panel L") { ProcessChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
+        TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut") }
+        TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
+        TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
+} viewport: {
+  Viewport(picture: "SCR-HELP-02/viewport.svg")
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    HStack(spacing: 8) { Text("Step 3 of 6 · Pick the shelf ▾").id("E2").ref("F-TYPE-4.AC2"); Callout(2); Spacer() }
+    HStack(alignment: .top, spacing: 8) {
+      StepCard(title: "Dado joint", done: ["1 Pick the joint", "2 Pick the side panel"], now: "3 Pick the shelf", next: ["4 Set the depth", "5 Set the fit", "6 Apply to all"]).id("E1").ref("F-TYPE-4.AC1")
+      Callout(1)
+    }
+    FormLayout {
+      FormRow("Depth:") { LineEdit("1/4 in") }
+    }
+    HStack(alignment: .top, spacing: 8) { Text("1/4 in deep: a third of the 3/4 in side panel").font(.caption).foregroundStyle(.secondary).id("E3"); Callout(3) }
+    FormLayout {
+      FormRow("Width:") { LineEdit("23/32 in") }
+      FormRow("Fit:") { ComboBox(items: ["Snug", "Loose"], currentText: "Snug") }
+    }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1 · preview", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<g stroke="#6b7278" stroke-width="1.3"><path d="M300 60h300v530H300z" fill="#eceae4"/><path d="M300 60h20v530h-20zM580 60h20v530h-20z" fill="#d8cdb8"/><path d="M320 60h260v16H320zM320 574h260v16H320zM320 400h260v14H320zM320 220h260v14H320z" fill="#d8cdb8"/></g><path d="M300 60h20v530h-20z" fill="#cfe0f4" stroke="#1f6fd0" stroke-width="3"/><path d="M320 220h260v14H320z" fill="#dcebfb" stroke="#5c9be0" stroke-width="1.2"/><path d="M312 220h8v14h-8z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.5" stroke-dasharray="4 2"/><path d="M470 228l0 19 5-4 3 8 4-2-3-7 6 0z" fill="#fff" stroke="#222"/><rect x="163" y="309" width="95" height="22" rx="3" fill="#fff"/><text x="210" y="324.5" text-anchor="middle" fill="#1f6fd0">Side panel L</text><path d="M256 320h42" stroke="#1f6fd0"/>
+</svg>
\ No newline at end of file
```
