---
id: SCR-LIB-02.CR-1
target: SCR-LIB-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 8a7f9794b8d5
to: 0982f08b8ff5
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,64 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "cam-slider — HackCAD", id: "SCR-LIB-02", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", selected: "NEMA 17 stepper", hint: "Enter accepts · Tab for next · Esc leaves the part where it is") tools: {
+  PrintTools(active: "Insert part")
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Far end plate") { ProcessChip(process: "print") }
+        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
+        TreeWidgetItem("2040 V-slot rail") { ProcessChip(process: "bought") }
+        TreeWidgetItem("NEMA 17 stepper") { PushButton("Footprint").id("E8"); Callout(8) }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  LineEdit("nema 17")
+  LibCard(picture: "SCR-LIB-02/motor.svg", name: "NEMA 17 stepper", size: "Body length 40 mm", selected: true)
+  LibCard(picture: "SCR-LIB-02/motor.svg", name: "NEMA 17 pancake", size: "42.3 mm square, short body")
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    VStack { Viewport(picture: "SCR-LIB-02/viewport.svg", cube: "shared/cube-iso.svg").id("E4") }.id("E5")
+    At(x: 446, y: 196) { Popup(width: 344, edge: .blue) {
+      HStack(spacing: 8) { Text("Fixed: flange on this face, shaft in this hole").bold(); Callout(6) }
+      HStack(spacing: 8) { Text("Enter · Tab for next").foregroundStyle(.secondary) }
+    }.id("E6") }
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout(alignment: .leading, spacing: 10) {
+    Text("NEMA 17 stepper").bold()
+    HStack(spacing: 6) { HStack(spacing: 6) { Label("Size:").frame(width: 64); ComboBox(items: ["Body length 34 mm", "Body length 40 mm", "Body length 48 mm"], currentText: "Body length 40 mm").frame(width: 152) }.id("E1"); Callout(1) }
+    HStack(spacing: 6) {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 6) { Label("Shaft length:").frame(width: 76); LineEdit("24 mm").frame(width: 140) }
+        HStack(spacing: 6) { Label("Width:").frame(width: 76); Image(systemName: "lock").font(.caption); Text("42.3 mm").foregroundStyle(.secondary) }
+      }
+      .id("E2")
+      Callout(2)
+    }
+    Separator()
+    HStack(spacing: 6) { Text("Insert as"); Callout(3) }
+    VStack(alignment: .leading, spacing: 6) {
+      SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 246)
+      Text("Footprint: cuts its holes into the part it sits on").font(.caption).foregroundStyle(.secondary)
+    }
+    .id("E3")
+    Separator()
+    HStack(spacing: 6) { Text("Holes in"); Callout(7) }
+    VStack(alignment: .leading, spacing: 6) { CheckBox("Far end plate", checked: true); CheckBox("Carriage"); CheckBox("2040 V-slot rail") }.id("E7")
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Rail"); Step(label: "Carriage"); Step(label: "Far end plate"); Step(label: "NEMA 17 · preview", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/motor.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="112" height="72" fill="#f1f3f5"/><rect x="30" y="10" width="52" height="52" rx="5" fill="#d4d9de" stroke="#6b7278" stroke-width="1.8"/><circle cx="56" cy="36" r="13" fill="#fff" stroke="#6b7278" stroke-width="1.8"/><circle cx="56" cy="36" r="3.5" fill="#6b7278"/><circle cx="37" cy="17" r="2.6" fill="#fff" stroke="#6b7278"/><circle cx="37" cy="55" r="2.6" fill="#fff" stroke="#6b7278"/><circle cx="75" cy="17" r="2.6" fill="#fff" stroke="#6b7278"/><circle cx="75" cy="55" r="2.6" fill="#fff" stroke="#6b7278"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M597.2 458.5L363.4 593.5L363.4 577.3L597.2 442.3z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M106.2 445.0L363.4 593.5L363.4 577.3L106.2 428.8z" fill="#c3c9cf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M340.0 293.8L597.2 442.3L363.4 577.3L106.2 428.8z" fill="#e9ecef" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M354.0 301.9L120.2 436.9L120.2 166.9L354.0 31.9z" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M106.2 428.8L120.2 436.9L120.2 166.9L106.2 158.8z" fill="#c3c9cf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M340.0 23.8L354.0 31.9L120.2 166.9L106.2 158.8z" fill="#e9ecef" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M210.2 233.7L210.6 228.1L211.8 222.2L213.8 216.1L216.5 210.1L219.8 204.4L223.7 199.1L227.9 194.3L232.4 190.3L237.1 187.2L241.8 184.9L246.3 183.7L250.6 183.5L254.4 184.4L257.7 186.3L260.4 189.2L262.4 193.0L263.6 197.5L264.0 202.7L263.6 208.3L262.4 214.2L260.4 220.3L257.7 226.3L254.4 232.0L250.6 237.3L246.3 242.1L241.8 246.1L237.1 249.2L232.4 251.5L227.9 252.7L223.7 252.9L219.8 252.0L216.5 250.1L213.8 247.2L211.8 243.4L210.6 238.9z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="2.4" stroke-linejoin="round" /><path d="M267.7 158.7L267.8 157.5L268.1 156.3L268.5 155.0L269.1 153.7L269.8 152.5L270.6 151.4L271.4 150.4L272.4 149.6L273.4 148.9L274.3 148.5L275.3 148.2L276.2 148.2L277.0 148.4L277.7 148.8L278.2 149.4L278.6 150.2L278.9 151.1L279.0 152.2L278.9 153.4L278.6 154.6L278.2 155.9L277.7 157.1L277.0 158.3L276.2 159.4L275.3 160.4L274.3 161.2L273.4 161.9L272.4 162.4L271.4 162.6L270.6 162.7L269.8 162.5L269.1 162.1L268.5 161.5L268.1 160.7L267.8 159.7z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-linejoin="round" /><path d="M195.3 200.5L195.3 199.3L195.6 198.1L196.0 196.8L196.6 195.6L197.3 194.4L198.1 193.3L199.0 192.3L199.9 191.5L200.9 190.8L201.8 190.3L202.8 190.1L203.7 190.0L204.5 190.2L205.2 190.6L205.7 191.2L206.1 192.0L206.4 193.0L206.5 194.0L206.4 195.2L206.1 196.4L205.7 197.7L205.2 199.0L204.5 200.2L203.7 201.3L202.8 202.3L201.8 203.1L200.9 203.8L199.9 204.2L199.0 204.5L198.1 204.5L197.3 204.3L196.6 203.9L196.0 203.3L195.6 202.5L195.3 201.6z" fill="#8db9ec" stroke="#1f6fd0" stroke-width="1.8" stroke-linejoin="round" /><path d="M267.7 242.4L267.8 241.2L268.1 240.0L268.5 238.7L269.1 237.4L269.8 236.2L270.6 235.1L271.4 234.1L272.4 233.3L273.4 232.6L274.3 232.2L275.3 231.9L276.2 231.9L277.0 232.1L277.7 232.5L278.2 233.1L278.6 233.9L278.9 234.8L279.0 235.9L278.9 237.1L278.6 238.3L278.2 239.6L277.7 240.8L277.0 242.0L276.2 243.1L275.3 244.1L274.3 244.9L273.4 245.6L272.4 246.1L271.4 246.3L270.6 246.4L269.8 246.2L269.1 245.8L268.5 245.2L268.1 244.4L267.8 243.4z" fill="#f3b4b4" stroke="#c62828" stroke-width="1.8" stroke-linejoin="round" stroke-dasharray="3 2"/><path d="M195.3 284.2L195.3 283.0L195.6 281.8L196.0 280.5L196.6 279.3L197.3 278.1L198.1 277.0L199.0 276.0L199.9 275.2L200.9 274.5L201.8 274.0L202.8 273.8L203.7 273.7L204.5 273.9L205.2 274.3L205.7 274.9L206.1 275.7L206.4 276.7L206.5 277.7L206.4 278.9L206.1 280.1L205.7 281.4L205.2 282.7L204.5 283.9L203.7 285.0L202.8 286.0L201.8 286.8L200.9 287.5L199.9 287.9L199.0 288.2L198.1 288.2L197.3 288.0L196.6 287.6L196.0 287.0L195.6 286.2L195.3 285.3z" fill="#f3b4b4" stroke="#c62828" stroke-width="1.8" stroke-linejoin="round" stroke-dasharray="3 2"/><path d="M237 218L485 361" stroke="#1f6fd0" stroke-width="1.6" stroke-dasharray="2 4"/><path d="M485 361L541 394" stroke="#1f6fd0" stroke-width="17"/><path d="M485 361L541 394" stroke="#bcd6f3" stroke-width="14"/><path d="M684.1 476.3L585.2 533.4L585.2 419.1L684.1 362.0z" fill="#aecdf0" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" stroke-dasharray="6 3" /><path d="M491.6 479.4L585.2 533.4L585.2 419.1L491.6 365.1z" fill="#bcd6f3" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" stroke-dasharray="6 3" /><path d="M590.5 308.0L684.1 362.0L585.2 419.1L491.6 365.1z" fill="#d3e4f8" stroke="#1f6fd0" stroke-width="1.3" stroke-linejoin="round" stroke-dasharray="6 3" /><rect x="520" y="592" width="126" height="24" rx="3" fill="#fff"/><text x="583" y="608" text-anchor="middle" fill="#222">NEMA 17 stepper</text><path d="M273 155L357 111" stroke="#1f6fd0"/><circle cx="368" cy="105" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="368" y="109.5" text-anchor="middle" fill="#fff" font-weight="700">4</text><path d="M201 281L130 301" stroke="#c62828"/><circle cx="117" cy="303" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="117" y="307.5" text-anchor="middle" fill="#fff" font-weight="700">5</text></svg>
\ No newline at end of file
```
