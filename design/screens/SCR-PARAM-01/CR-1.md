---
id: SCR-PARAM-01.CR-1
target: SCR-PARAM-01
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 0360aa62d4ca
to: 5e4746d81115
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,77 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "bit-bins — HackCAD", id: "SCR-PARAM-01", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", hint: "Type a name and value · formulas can use other parameters") tools: {
+  PrintTools(active: "Parameters")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
+        TreeWidgetItem("Bin") { ProcessChip(process: "print") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-PARAM-01/viewport.svg", cube: "shared/cube-iso.svg")
+    At(x: 12, y: 12) { FloatPanel(width: 676) {
+      HStack(spacing: 8) {
+        Text("Parameters").font(.headline)
+        TabBar(items: ["Values", "Variants"], selection: "Values").id("E8"); Callout(8)
+        Spacer()
+        LineEdit(placeholderText: "Find a parameter").frame(width: 170).id("E7"); Callout(7)
+        PushButton("+ Add").id("E1"); Callout(1)
+      }
+      VStack(alignment: .leading, spacing: 0) {
+        HStack(spacing: 8) {
+          Text("Name").bold().frame(width: 150, alignment: .leading)
+          Text("Value").bold().frame(width: 160, alignment: .leading)
+          Text("Result").bold().frame(width: 218, alignment: .leading)
+          Text("Uses").bold().frame(width: 40, alignment: .leading)
+        }
+        .padding(.vertical, 4)
+        Divider()
+        HStack(spacing: 8) { ScopeHead(name: "Project").id("E4"); Callout(4) }
+        HStack(spacing: 8) { Text("▾ System").padding(.leading, 16).id("E5"); Callout(5) }
+        ParamRow(name: "grid", value: "42", result: "42 mm", uses: "6")
+        ParamRow(name: "unit_h", value: "7", result: "7 mm", uses: "3")
+        ParamRow(name: "plate_x", value: "3", result: "3", uses: "2")
+        ParamRow(name: "plate_y", value: "2", result: "2", uses: "2")
+        Text("▾ Bin").padding(.leading, 16)
+        ParamRow(name: "units_x", value: "2", result: "2", uses: "4")
+        ParamRow(name: "units_y", value: "1", result: "1", uses: "4")
+        ParamRow(name: "units_h", value: "3", result: "3", uses: "2")
+        HStack(spacing: 8) { ParamRow(name: "wall", value: "1.2", result: "1.2 mm", uses: "10", editing: true).id("E2"); Callout(2) }
+        ParamRow(name: "dividers", value: "1", result: "1", uses: "1")
+        HStack(spacing: 8) { ParamRow(name: "magnets", value: "Yes", result: "Yes", uses: "1", yesno: true).id("E3"); Callout(3) }
+        ScopeHead(name: "Part: Bin")
+        ParamRow(name: "inner_w", value: "units_x * grid - 2 * wall", result: "81.6 mm", uses: "2")
+        ScopeHead(name: "Printer", locked: true)
+        ParamRow(name: "printer.slip", value: "0.2", result: "0.2 mm", uses: "1", locked: true) { Link("From Prusa MK4", destination: "#").id("E6"); Callout(6) }
+        ParamRow(name: "printer.press", value: "0.05", result: "0.05 mm", uses: "1", locked: true) { Link("From Prusa MK4", destination: "#") }
+        ScopeHead(name: "Material", open: false, locked: true)
+        ScopeHead(name: "Library parts", open: false)
+      }
+      HStack(spacing: 8) { Spacer(); Callout(9); PushButton("Done", default: true).id("E9") }
+    } }
+    At(x: 600, y: 380) { Popup(width: 190) {
+      HStack { Link("Width of Sketch 1", destination: "#"); Spacer(); Callout(10) }
+      Link("Extrude 2 distance", destination: "#")
+    }
+    .id("E10") }
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout { Text("Select something to see its settings").foregroundStyle(.secondary); Spacer() }.padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Extrude 2"); Step(label: "Magnet holes")
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M880.1 589.6L720.0 682.0L720.0 671.0L880.1 578.6z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M480.0 543.4L720.0 682.0L720.0 671.0L480.0 532.4z" fill="#c3c9cf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M640.0 440.0L880.1 578.6L720.0 671.0L480.0 532.4z" fill="#e9ecef" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M640.0 446.6L708.6 486.2L640.0 525.8L571.4 486.2z" fill="#f4f6f7" stroke="#8a9299" stroke-width="0.9" stroke-linejoin="round" /><path d="M560.0 492.8L628.6 532.4L560.0 572.0L491.4 532.4z" fill="#f4f6f7" stroke="#8a9299" stroke-width="0.9" stroke-linejoin="round" /><path d="M720.0 492.8L788.6 532.4L720.0 572.0L651.4 532.4z" fill="#f4f6f7" stroke="#8a9299" stroke-width="0.9" stroke-linejoin="round" /><path d="M640.0 539.0L708.6 578.6L640.0 618.2L571.4 578.6z" fill="#f4f6f7" stroke="#8a9299" stroke-width="0.9" stroke-linejoin="round" /><path d="M800.0 539.0L868.6 578.6L800.0 618.2L731.5 578.6z" fill="#f4f6f7" stroke="#8a9299" stroke-width="0.9" stroke-linejoin="round" /><path d="M720.0 585.2L788.6 624.8L720.0 664.4L651.4 624.8z" fill="#f4f6f7" stroke="#8a9299" stroke-width="0.9" stroke-linejoin="round" /><path d="M640.0 433.4L792.4 521.4L720.0 563.2L567.6 475.2z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M640.0 433.4L567.6 475.2L567.6 431.2L640.0 389.4z" fill="#aecff2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M640.0 433.4L792.4 521.4L792.4 477.4L640.0 389.4z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M718.1 478.5L645.7 520.3L645.7 482.9L718.1 441.1z" fill="#aecff2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M714.3 438.9L718.1 441.1L645.7 482.9L641.9 480.7z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M800.0 525.8L720.0 572.0L720.0 523.6L800.0 477.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M560.0 479.6L720.0 572.0L720.0 523.6L560.0 431.2z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M790.5 533.5L721.9 573.1L721.9 570.9L798.1 526.9z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M569.5 487.3L638.1 526.9L638.1 524.7L561.9 480.7z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M649.5 533.5L718.1 573.1L718.1 570.9L641.9 526.9z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M640.0 385.0L800.0 477.4L720.0 523.6L560.0 431.2zM640.0 389.4L567.6 431.2L720.0 519.2L792.4 477.4z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.3" fill-rule="evenodd"/></svg>
\ No newline at end of file
```
