---
id: DLG-ELEC-06.CR-1
target: DLG-ELEC-06
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 10183a157c52
to: 9b1ac5dfa929
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,63 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "camera-slider — HackCAD", id: "DLG-ELEC-06", device: .fit, chrome: "none")
+
+WindowAndStates(title: "camera-slider — HackCAD") window: {
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "16 standoffs", hint: "Drag modules on the plate · they push apart to keep 2 mm clear") tools: {
+  HBoxLayout(spacing: 0) { ToolButton("Model"); ToolButton("Motion"); ToolButton("Electronics", checked: true) }
+  Separator()
+  ToolButton("Place module"); ToolButton("Mounting plate", checked: true); ToolButton("Wiring"); ToolButton("Cable chain"); ToolButton("Enclosure"); ToolButton("Pin map"); ToolButton("Design check")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("ESP32 DevKit") { ProcessChip(process: "bought") }
+    TreeWidgetItem("TMC2209 × 2") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Buck 12 V to 5 V") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Mounting plate") { ProcessChip(process: "print", on: true) }.selected()
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library · Electronics")
+  ListWidget { ListWidgetItem("ESP32 DevKit"); ListWidgetItem("TMC2209 driver"); ListWidgetItem("DC barrel jack"); ListWidgetItem("Buck 12 V to 5 V") }
+} viewport: {
+  BoardPicture(picture: "DLG-ELEC-06/plate.svg", height: 648).frame(height: 682).id("E5")
+} right: {
+  VBoxLayout(spacing: 9) {
+    Label("Mounting plate").bold()
+    HBoxLayout(spacing: 6) { Label("Modules"); Callout(1) }
+    TableView(columns: ["Module", "Holes"], rows: [["ESP32 DevKit", "4"], ["TMC2209 driver", "4"], ["TMC2209 driver", "4"], ["Buck 12 V to 5 V", "4"]], selection: [2], rowHeaders: false).id("E1")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Plate"); Callout(2) }
+    VBoxLayout(spacing: 6) {
+      ComboBox(items: ["Fit to modules"], currentText: "Fit to modules")
+      HBoxLayout(spacing: 6) { Label("Thickness:"); LineEdit("3 mm") }
+    }
+    .id("E2")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Standoffs"); Callout(3) }
+    VBoxLayout(spacing: 6) {
+      ComboBox(items: ["Heat-set insert", "Screw into plastic"], currentText: "Heat-set insert")
+      HBoxLayout(spacing: 6) { Label("Height:"); LineEdit("6 mm") }
+      Text("16 standoffs · M2.5 heat-set inserts").foregroundStyle(.secondary)
+    }
+    .id("E3")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Spacing:"); LineEdit("2 mm").id("E4"); Callout(4) }
+    Spacer()
+    OkCancel()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Gear link"); Step(label: "Modules"); Step(label: "Mounting plate · preview", state: "active")
+  RollbackBar()
+}
+} states: {
+  OtherState(when: "The panel when one module is dropped on a body", width: 330) {
+    Label("Insert as").bold()
+    HBoxLayout(spacing: 8) {
+      VBoxLayout(spacing: 7) { RadioButton("Part"); RadioButton("Part + standoffs", checked: true); RadioButton("Reference") }.id("E6")
+      Callout(6); Spacer()
+    }
+    OkCancel()
+  }
+}
--- /dev/null
+++ b/plate.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 648" width="904" height="648" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="648" fill="#f7f8fa"/><rect x="150" y="66" width="562.4" height="501.6" fill="#9cc3ee" stroke="#1f6fd0" stroke-width="2" rx="14" fill-opacity=".4" stroke-dasharray="8 5"/><rect x="484.4" y="263.6" width="114" height="152" fill="none" stroke="#7b828a" stroke-width="1.4" rx="4" stroke-dasharray="4 4"/><rect x="195.6" y="119.2" width="212.8" height="395.2" fill="#23282e" stroke="#222" stroke-width="1.4" rx="4" /><circle cx="214.6" cy="138.2" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="214.6" cy="138.2" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="214.6" cy="495.4" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="214.6" cy="495.4" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="389.4" cy="138.2" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="389.4" cy="138.2" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="389.4" cy="495.4" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="389.4" cy="495.4" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><text x="302" y="320.8" text-anchor="middle" fill="#fff" font-weight="600" >ESP32 DevKit</text><rect x="256.4" y="113.2" width="91.2" height="30" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><rect x="438.8" y="111.6" width="114" height="152" fill="#6b4fb0" stroke="#222" stroke-width="1.4" rx="4" /><circle cx="457.8" cy="130.6" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="457.8" cy="130.6" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="457.8" cy="244.6" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="457.8" cy="244.6" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="533.8" cy="130.6" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="533.8" cy="130.6" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="533.8" cy="244.6" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="533.8" cy="244.6" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><text x="495.8" y="191.6" text-anchor="middle" fill="#fff" font-weight="600" >TMC2209</text><rect x="438.8" y="324.4" width="114" height="152" fill="#6b4fb0" stroke="#222" stroke-width="1.4" rx="4" /><circle cx="457.8" cy="343.4" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="457.8" cy="343.4" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="457.8" cy="457.4" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="457.8" cy="457.4" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="533.8" cy="343.4" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="533.8" cy="343.4" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="533.8" cy="457.4" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="533.8" cy="457.4" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><text x="495.8" y="404.4" text-anchor="middle" fill="#fff" font-weight="600" >TMC2209</text><rect x="568" y="309.2" width="114" height="182.4" fill="#2f8a4e" stroke="#222" stroke-width="1.4" rx="4" /><circle cx="587" cy="328.2" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="587" cy="328.2" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="587" cy="472.6" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="587" cy="472.6" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="663" cy="328.2" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="663" cy="328.2" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="663" cy="472.6" r="10.925" fill="#d9a441" stroke="#7a5a1e" stroke-width="1.2" /><circle cx="663" cy="472.6" r="7.91667" fill="#fff" stroke="#6b7278" stroke-width="1" /><text x="625" y="404.4" text-anchor="middle" fill="#fff" font-weight="600" >Buck 5 V</text><rect x="435.8" y="321.4" width="120" height="158" fill="none" stroke="#1f6fd0" stroke-width="2.2" rx="5" /><path d="M552.8 503L568 503" stroke="#444" stroke-width="1" fill="none" /><path d="M552.8 476.4L552.8 514.4" stroke="#444" stroke-width="1" fill="none" /><path d="M568 491.6L568 514.4" stroke="#444" stroke-width="1" fill="none" /><rect x="541.68" y="518.2" width="37.44" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="560.4" y="532" text-anchor="middle" fill="#222" font-size="12" >2 mm</text><path d="M598.4 278.8L636.4 218" stroke="#7b828a" stroke-width="1" fill="none" /><rect x="601.78" y="195.2" width="69.24" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="636.4" y="209" text-anchor="middle" fill="#555" font-size="12" >Old place</text><path d="M150 601.6L712.4 601.6" stroke="#444" stroke-width="1" fill="none" /><path d="M150 596.6L150 606.6" stroke="#444" stroke-width="1" fill="none" /><path d="M712.4 596.6L712.4 606.6" stroke="#444" stroke-width="1" fill="none" /><rect x="409.3" y="590.2" width="43.8" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="431.2" y="604" text-anchor="middle" fill="#222" font-size="12" >74 mm</text><path d="M110 66L110 567.6" stroke="#444" stroke-width="1" fill="none" /><path d="M105 66L115 66" stroke="#444" stroke-width="1" fill="none" /><path d="M105 567.6L115 567.6" stroke="#444" stroke-width="1" fill="none" /><rect x="88.1" y="305.4" width="43.8" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="110" y="319.2" text-anchor="middle" fill="#222" font-size="12" >66 mm</text><circle cx="170" cy="42" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="170" y="46.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">5</text></svg>
\ No newline at end of file
```
