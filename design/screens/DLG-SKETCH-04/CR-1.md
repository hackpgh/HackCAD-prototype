---
id: DLG-SKETCH-04.CR-1
target: DLG-SKETCH-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 8af6fff3d1d1
to: 3f906cf4d104
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/canvas.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M50 50V650M80 50V650M110 50V650M140 50V650M170 50V650M200 50V650M230 50V650M260 50V650M290 50V650M320 50V650M350 50V650M380 50V650M410 50V650M440 50V650M470 50V650M500 50V650M530 50V650M560 50V650M590 50V650M620 50V650M50 50H620M50 80H620M50 110H620M50 140H620M50 170H620M50 200H620M50 230H620M50 260H620M50 290H620M50 320H620M50 350H620M50 380H620M50 410H620M50 440H620M50 470H620M50 500H620M50 530H620M50 560H620M50 590H620M50 620H620M50 650H620" stroke="#e1e5ea" fill="none"/><path d="M70 250H580V450H70z" stroke="#6b7278" stroke-width="1.3" fill="#d4d9de" stroke-linejoin="round"/><path d="M70 285H580V305H70z" stroke="#6b7278" stroke-width="1.1" fill="#b9c0c7" stroke-linejoin="round"/><path d="M70 395H580V415H70z" stroke="#6b7278" stroke-width="1.1" fill="#b9c0c7" stroke-linejoin="round"/><path d="M70 285H580M70 305H580" stroke="#1f6fd0" stroke-width="2" fill="none" stroke-linejoin="round" stroke-dasharray="7 4"/><path d="M70 395H580M70 415H580" stroke="#1f6fd0" stroke-width="2" fill="none" stroke-linejoin="round" stroke-dasharray="7 4"/><g transform="translate(100 295)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1"/><path d="M-1 -2H-3a2.5 2.5 0 0 0 0 5H-1M1 -2H3a2.5 2.5 0 0 1 0 5H1M-2 .5H2" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g><g transform="translate(100 405)"><rect x="-9" y="-9" width="18" height="18" rx="3" fill="#fff" stroke="#1f6fd0" stroke-width="1"/><path d="M-1 -2H-3a2.5 2.5 0 0 0 0 5H-1M1 -2H3a2.5 2.5 0 0 1 0 5H1M-2 .5H2" stroke="#1f6fd0" stroke-width="1.5" fill="none"/></g><circle cx="150" cy="268" r="9" stroke="#1f6fd0" stroke-width="3" fill="#cfe3fb"/><circle cx="150" cy="432" r="9" stroke="#1f6fd0" stroke-width="3" fill="#cfe3fb"/><circle cx="500" cy="268" r="9" stroke="#1f6fd0" stroke-width="3" fill="#cfe3fb"/><circle cx="500" cy="432" r="9" stroke="#1f6fd0" stroke-width="3" fill="#cfe3fb"/><path d="M180 155H470a60 60 0 0 1 60 60V525a20 20 0 0 1 -20 20H140a20 20 0 0 1 -20 -20V215a60 60 0 0 1 60 -60z" stroke="#1b1f23" stroke-width="2.4" fill="none" stroke-linejoin="round"/><path d="M120 112H530M120 150V107M530 150V107" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M120 112L128.0 115.2L128.0 108.8z" fill="#56606a"/><path d="M530 112L522.0 108.8L522.0 115.2z" fill="#56606a"/><rect x="307.2" y="101" width="35.6" height="22" rx="3" fill="#fff" stroke="none"/><text x="325.0" y="116.5" text-anchor="middle" fill="#222" font-size="13">200</text><text x="325" y="354" text-anchor="middle" fill="#222" font-size="13" font-weight="600">Y rail, C-beam</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,53 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/sketch"
+@Screen(title: "cast side plate — HackCAD", id: "DLG-SKETCH-04", device: .wide)
+
+SketchWindow(type: "Machining", tabs: ["Model", "Assembly", "Drawing", "CAM"]) tools: {
+  SketchTools(active: "Project"); Spacer(); FinishSketch()
+} left: {
+  TreePanel(shelves: ["Hardware", "Motion"]) {
+    TreeWidgetItem("Y rails, C-beam × 2") { ProcessChip(process: "bought") }
+    TreeWidgetItem("X beam, C-beam") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Lead screws × 2") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Sketch: plate").selected()
+  }
+} viewport: {
+  CanvasStage(picture: "DLG-SKETCH-04/canvas.svg") {
+    Popup(width: 270) {
+      HStack(spacing: 6) { ComboBox(items: ["Y rail, C-beam"], currentText: "Y rail, C-beam").frame(maxWidth: .infinity).id("E1"); Callout(1) }
+      HStack(spacing: 6) { LineEdit(placeholderText: "Find a feature").frame(maxWidth: .infinity).id("E3"); Callout(3) }
+      HStack(alignment: .top, spacing: 6) {
+        VStack(alignment: .leading, spacing: 5) {
+          CheckBox("Outer V-slot, left", checked: true)
+          CheckBox("Outer V-slot, right", checked: true)
+          CheckBox("Inner V-slot, left")
+          CheckBox("Inner V-slot, right")
+          CheckBox("Top V-slot")
+          CheckBox("Bottom V-slot")
+          CheckBox("End holes")
+          CheckBox("Mounting holes (4)", checked: true).padding(3).frame(maxWidth: .infinity, alignment: .leading).border(.blue).cornerRadius(2)
+          CheckBox("Centre bore")
+          CheckBox("Left end")
+          CheckBox("Right end")
+        }
+        .padding(6).frame(maxWidth: .infinity, alignment: .leading).border(.separator).id("E2")
+        Callout(2)
+      }
+      HStack(spacing: 6) { Spacer(); Callout(4); PushButton("Done", default: true).id("E4") }
+    }
+    .position(x: 748, y: 350)
+  }
+} hint: {
+  Label("Click edges of other parts to project them · dashed blue = projected")
+  Spacer()
+  ShowToggle()
+} right: {
+  RulesPanel(count: 3) {
+    Text("Plate outline").bold(); RuleRow(glyph: "—", rule: "Top edge is horizontal"); RuleRow(glyph: "|", rule: "Right edge is vertical"); RuleRow(glyph: "↔", rule: "Width is 200")
+  }
+} history: {
+  Step(label: "Rails"); Step(label: "Beam"); Step(label: "Screws"); Step(label: "Sketch: plate", state: "active"); RollbackBar()
+} status: {
+  Label("Fully defined")
+}
```
