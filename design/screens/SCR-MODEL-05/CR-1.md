---
id: SCR-MODEL-05.CR-1
target: SCR-MODEL-05
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 8fab06a9a6a5
to: dc594d3e7d77
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,48 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/model"
+@Screen(title: "cam-slider — HackCAD", id: "SCR-MODEL-05", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "1 region selected", hint: "Drag the arrow or type a distance; Enter commits") tools: {
+  PrintTools(active: "Extrude")
+} left: {
+  LeftPanel(shelves: ["Hardware", "Printer parts", "Motion"]) {
+    TreeWidgetItem("Rail · 2040 × rail_len") { ProcessChip(process: "cut") }
+    TreeWidgetItem("NEMA 17 motor") { ProcessChip(process: "bought") }
+    TreeWidgetItem("GT2 pulley 20T") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Sketch: end").selected()
+  }
+} viewport: {
+  Viewport(picture: "SCR-MODEL-05/viewport.svg", cube: "shared/cube-iso.svg").id("E9")
+} right: {
+  Label("Extrude").bold().padding(.horizontal, 6)
+  VBoxLayout(spacing: 9) {
+    FormLayout {
+      FormRow("Profile:") { LineEdit("1 region", clearButtonEnabled: true); Callout(1) }.id("E1")
+      FormRow("Distance:") { LineEdit("8 mm").state(.focused).id("E8"); PushButton("To face"); Callout(2) }.id("E2")
+      FormRow("Direction:") { ComboBox(items: ["One side", "Symmetric", "Two distances"], currentText: "One side"); Callout(3) }.id("E3")
+      FormRow("Start:") { ComboBox(items: ["On the sketch", "Offset"], currentText: "On the sketch"); Callout(4) }.id("E4")
+      FormRow("Taper:") { LineEdit("0°"); Callout(5) }.id("E5")
+    }
+    VStack(alignment: .leading, spacing: 5) {
+      HStack(spacing: 8) { Text("Operation:"); Callout(6) }
+      SegmentedControl(items: ["New body", "Join", "Cut", "Intersect"], selection: "New body")
+    }
+    .id("E6")
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) { Text("Socket").bold(); Callout(7) }
+      FormLayout {
+        FormRow("Part it holds:") { LineEdit("Rail · 2040") }
+        FormRow("Depth:") { LineEdit("10 mm") }
+        FormRow("Fit:") { ComboBox(items: ["Clearance", "Running", "Slip", "Press"], currentText: "Slip") }
+      }
+    }
+    .padding(8).border(.separator).cornerRadius(3).id("E7")
+    Spacer()
+    HBoxLayout(spacing: 8) { Callout(10); Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }.id("E10")
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Rail"); Step(label: "Motor + pulley"); Step(label: "Sketch: end"); Step(label: "Extrude 1 · preview", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-width="1.2" stroke-linejoin="round" stroke-linecap="round"><rect width="904" height="682" fill="#f7f8fa"/><path d="M382.7 113.9L379.9 114.9L408.1 124.2L410.9 123.1z" fill="#88b3e4" fill-opacity="0.6"/><path d="M382.7 113.9L379.9 114.9M408.1 124.2L410.9 123.1M382.7 113.9L410.9 123.1" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M241.5 462.5L243.9 463.4L272.1 472.7L269.7 471.8z" fill="#6584a9" fill-opacity="0.6"/><path d="M241.5 462.5L243.9 463.4M272.1 472.7L269.7 471.8M243.9 463.4L272.1 472.7" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M239.9 459.9L241.5 462.5L269.7 471.8L268.1 469.2z" fill="#7296bf" fill-opacity="0.6"/><path d="M239.9 459.9L241.5 462.5M269.7 471.8L268.1 469.2" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M239.3 455.9L239.9 459.9L268.1 469.2L267.5 465.2z" fill="#7fa7d5" fill-opacity="0.6"/><path d="M239.3 455.9L239.9 459.9M268.1 469.2L267.5 465.2" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M379.9 114.9L246.7 204.2L274.9 213.5L408.1 124.2z" fill="#8db9eb" fill-opacity="0.6"/><path d="M379.9 114.9L246.7 204.2M274.9 213.5L408.1 124.2" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M239.3 220.5L239.3 455.9L267.5 465.2L267.5 229.8z" fill="#85aedf" fill-opacity="0.6"/><path d="M239.3 220.5L239.3 455.9M267.5 465.2L267.5 229.8" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M246.7 204.2L243.9 207L272.1 216.2L274.9 213.5z" fill="#8fbbec" fill-opacity="0.6"/><path d="M246.7 204.2L243.9 207M272.1 216.2L274.9 213.5" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M243.9 207L241.5 211L269.7 220.3L272.1 216.2z" fill="#92bced" fill-opacity="0.6"/><path d="M243.9 207L241.5 211M269.7 220.3L272.1 216.2" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M239.9 215.8L239.3 220.5L267.5 229.8L268.1 225.1z" fill="#8ab5e7" fill-opacity="0.6"/><path d="M239.9 215.8L239.3 220.5M267.5 229.8L268.1 225.1" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M241.5 211L239.9 215.8L268.1 225.1L269.7 220.3z" fill="#90bbed" fill-opacity="0.6"/><path d="M241.5 211L239.9 215.8M268.1 225.1L269.7 220.3" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M408.1 382.3L410.9 379.6L413.3 375.5L414.9 370.7L415.5 366L415.5 130.6L414.9 126.6L413.3 124L410.9 123.1L408.1 124.2L274.9 213.5L272.1 216.2L269.7 220.3L268.1 225.1L267.5 229.8L267.5 465.2L268.1 469.2L269.7 471.8L272.1 472.7L274.9 471.6z" fill="#6483a7" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4" fill-opacity="0.6"/><path d="M366.2 330.7L358.8 335.7L781.4 474.6L788.8 469.7z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M366.2 330.7L358.8 335.7M781.4 474.6L788.8 469.7M366.2 330.7L788.8 469.7M358.8 335.7L781.4 474.6" fill="none" stroke="#6b7278"/><path d="M348.9 357.5L348.9 368.9L771.6 507.8L771.6 496.4z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M348.9 357.5L348.9 368.9M771.6 507.8L771.6 496.4M348.9 357.5L771.6 496.4M348.9 368.9L771.6 507.8" fill="none" stroke="#6b7278"/><path d="M366.2 254.8L358.8 259.7L781.4 398.7L788.8 393.7z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M366.2 254.8L358.8 259.7M781.4 398.7L788.8 393.7M366.2 254.8L788.8 393.7M358.8 259.7L781.4 398.7" fill="none" stroke="#6b7278"/><path d="M316.8 363.8L316.8 390.4L739.5 529.3L739.5 502.7z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M316.8 363.8L316.8 390.4M739.5 529.3L739.5 502.7M316.8 363.8L739.5 502.7M316.8 390.4L739.5 529.3" fill="none" stroke="#6b7278"/><path d="M324.2 358.8L316.8 363.8L739.5 502.7L746.9 497.8z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M324.2 358.8L316.8 363.8M739.5 502.7L746.9 497.8M324.2 358.8L746.9 497.8M316.8 363.8L739.5 502.7" fill="none" stroke="#6b7278"/><path d="M324.2 336L324.2 358.8L746.9 497.8L746.9 475z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M324.2 336L324.2 358.8M746.9 497.8L746.9 475M324.2 336L746.9 475M324.2 358.8L746.9 497.8" fill="none" stroke="#6b7278"/><path d="M366.2 205.4L348.9 217L771.6 355.9L788.8 344.4z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M366.2 205.4L348.9 217M771.6 355.9L788.8 344.4M366.2 205.4L788.8 344.4M348.9 217L771.6 355.9" fill="none" stroke="#6b7278"/><path d="M348.9 217L348.9 228.4L771.6 367.3L771.6 355.9z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M348.9 217L348.9 228.4M771.6 367.3L771.6 355.9M348.9 217L771.6 355.9M348.9 228.4L771.6 367.3" fill="none" stroke="#6b7278"/><path d="M316.8 287.9L316.8 341L739.5 480L739.5 426.8z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M316.8 287.9L316.8 341M739.5 480L739.5 426.8M316.8 287.9L739.5 426.8M316.8 341L739.5 480" fill="none" stroke="#6b7278"/><path d="M348.9 228.4L334.1 238.3L756.8 377.3L771.6 367.3z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M348.9 228.4L334.1 238.3M756.8 377.3L771.6 367.3M348.9 228.4L771.6 367.3M334.1 238.3L756.8 377.3" fill="none" stroke="#6b7278"/><path d="M324.2 282.9L316.8 287.9L739.5 426.8L746.9 421.8z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M324.2 282.9L316.8 287.9M739.5 426.8L746.9 421.8M324.2 282.9L746.9 421.8M316.8 287.9L739.5 426.8" fill="none" stroke="#6b7278"/><path d="M324.2 260.1L324.2 282.9L746.9 421.8L746.9 399.1z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M324.2 260.1L324.2 282.9M746.9 421.8L746.9 399.1M324.2 260.1L746.9 399.1M324.2 282.9L746.9 421.8" fill="none" stroke="#6b7278"/><path d="M334.1 226.9L316.8 238.5L739.5 377.4L756.8 365.9z" fill="#d3d8dd" stroke="#d3d8dd"/><path d="M334.1 226.9L316.8 238.5M739.5 377.4L756.8 365.9M334.1 226.9L756.8 365.9M316.8 238.5L739.5 377.4" fill="none" stroke="#6b7278"/><path d="M316.8 238.5L316.8 265.1L739.5 404L739.5 377.4z" fill="#c8cdd1" stroke="#c8cdd1"/><path d="M316.8 238.5L316.8 265.1M739.5 404L739.5 377.4M316.8 238.5L739.5 377.4M316.8 265.1L739.5 404" fill="none" stroke="#6b7278"/><path d="M739.5 529.3L756.8 517.7L756.8 506.3L771.6 496.4L771.6 507.8L788.8 496.2L788.8 469.7L781.4 474.6L781.4 451.8L788.8 446.9L788.8 393.7L781.4 398.7L781.4 375.9L788.8 370.9L788.8 344.4L771.6 355.9L771.6 367.3L756.8 377.3L756.8 365.9L739.5 377.4L739.5 404L746.9 399.1L746.9 421.8L739.5 426.8L739.5 480L746.9 475L746.9 497.8L739.5 502.7z" fill="#969a9d" stroke="#6b7278"/><path d="M307 229.9L307 412.2L342.2 423.7L342.2 241.5z" fill="#85aedf" fill-opacity="0.45"/><path d="M307 229.9L307 412.2M342.2 423.7L342.2 241.5M307 229.9L342.2 241.5M307 412.2L342.2 423.7" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M376 183.6L307 229.9L342.2 241.5L411.2 195.2z" fill="#8db9eb" fill-opacity="0.45"/><path d="M376 183.6L307 229.9M342.2 241.5L411.2 195.2M376 183.6L411.2 195.2M307 229.9L342.2 241.5" fill="none" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4"/><path d="M342.2 423.7L411.2 377.4L411.2 195.2L342.2 241.5z" fill="#6483a7" stroke="#1f6fd0" stroke-width="2" stroke-dasharray="7 4" fill-opacity="0.45"/><path d="M239.3 338.2L162 312.8" fill="none" stroke="#1f6fd0" stroke-width="4"/><path d="M147.7 308.1L164.6 305L159.4 320.7z" fill="#1f6fd0"/><path d="M51.7 290.1L139.7 290.1L139.7 318.1L51.7 318.1z" fill="#fff" stroke="#1f6fd0" stroke-width="1.6"/><path d="M58.7 300.1L65.7 296.1L72.7 300.1L72.7 308.1L65.7 312.1L58.7 308.1z" fill="#cfe1f7" stroke="#1f6fd0" stroke-width="1.2"/><path d="M58.7 300.1L65.7 304.1L72.7 300.1" fill="none" stroke="#1f6fd0" stroke-width="1.2"/><path d="M65.7 304.1L65.7 312.1z" fill="none" stroke="#1f6fd0" stroke-width="1.2"/><text x="109.7" y="309.1" font-size="13" fill="#222" text-anchor="middle" font-weight="700">8 mm</text><circle cx="95.7" cy="272.1" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="95.7" y="276.6" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">8</text><circle cx="411.3" cy="91.9" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="411.3" y="96.4" font-size="13" text-anchor="middle" fill="#fff" font-weight="700">9</text><path d="M307 434.2L342.2 445.7M308.5 429.4L305.4 438.9M343.7 441L340.6 450.5" stroke="#444" fill="none"/><rect x="295" y="453" width="47.1" height="21" rx="3" fill="#fff"/><text x="318.6" y="467" font-size="13" fill="#222" text-anchor="middle">10 mm</text></svg>
\ No newline at end of file
```
