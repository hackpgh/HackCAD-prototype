---
id: SCR-WOOD-09.CR-1
target: SCR-WOOD-09
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 4ac34517e3ca
to: 9c336fbc8c31
---

## Clauses

@ E4 edit
~ By process | export window | one row per process with its bodies and its files: "Cut · 12 parts · cut list, plans", "Laser · 1 part · [-DXF"-]{+DXF"; a project with a wiring list or a board also has "Electronics · wiring list"+}

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,101 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/wood"
+@Screen(title: "mill stand — HackCAD", id: "SCR-WOOD-09", device: .wide)
+
+// One line of the chip menu.
+struct ProcessLine: View {
+  var process: String
+  var line: String
+  var now: Bool = false
+  var body: some View {
+    HStack(spacing: 8) { Text(now ? "✓" : "").frame(width: 12); WoodChip(process: process); Text(line); Spacer() }
+      .padding(4)
+  }
+}
+
+// One process of the export window.
+struct ExportRow: View {
+  var process: String
+  var title: String
+  var bodies: String
+  var body: some View {
+    HStack(spacing: 10) {
+      if process == "" { Spacer().frame(width: 74) } else { WoodChip(process: process) }
+      VStack(alignment: .leading, spacing: 1) { Text(title).bold(); Text(bodies).font(.caption).foregroundStyle(.secondary) }
+      Spacer()
+    }
+    .padding(8).frame(maxWidth: .infinity)
+  }
+}
+
+AppWindow(selected: "Pod face", hint: "Click a chip to change how a part is made") tools: {
+  WoodTools()
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      HStack(spacing: 6) { Label("Process"); ComboBox(items: ["All", "cut", "laser", "print", "bought", "ref"], currentText: "All").id("E3"); Callout(3) }
+      TreeWidget {
+        TreeWidgetItem("Mill") { WoodChip(process: "ref") }
+        TreeWidgetItem("Cabinet × 5") { WoodChip(process: "cut") }
+        TreeWidgetItem("Drawers × 3") { WoodChip(process: "cut") }
+        TreeWidgetItem("Pod × 4") { WoodChip(process: "cut") }
+        TreeWidgetItem("Pod face") { WoodChip(process: "laser", on: true) }.selected()
+        TreeWidgetItem("Controls × 6") { WoodChip(process: "bought") }
+        TreeWidgetItem("Enclosure") { WoodChip(process: "print") }
+        TreeWidgetItem("Enclosure lid") { WoodChip(process: "print") }
+        TreeWidgetItem("Collet rack") { WoodChip(process: "print") }
+      }
+      .id("E1")
+      HStack { Spacer(); Callout(1) }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  LibraryShelves()
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-WOOD-09/viewport.svg", cube: "shared/cube-iso.svg")
+    VStack { Floating(width: 400) {
+      HStack(spacing: 8) { Text("Process").bold(); Callout(2) }
+      VStack(alignment: .leading, spacing: 0) {
+        ProcessLine(process: "print", line: "3D printed")
+        ProcessLine(process: "cut", line: "Cut from stock in the wood shop")
+        ProcessLine(process: "laser", line: "Laser cut or engraved from sheet", now: true)
+        ProcessLine(process: "CNC", line: "Machined on a CNC")
+        ProcessLine(process: "cast", line: "Cast from a pattern, then machined")
+        ProcessLine(process: "bought", line: "A library part you buy")
+        ProcessLine(process: "ref", line: "Reference only: checked, never made")
+      }
+      .id("E2")
+    } }
+    .padding(.leading, 8).padding(.top, 84)
+    VStack { Floating(width: 470) {
+      HStack(spacing: 8) { Text("Export").font(.headline); Spacer(); Text("✕") }
+      HStack(spacing: 8) { Text("By process").bold(); Callout(4) }
+      VStack(spacing: 0) {
+        ExportRow(process: "cut", title: "Cut · 12 parts · cut list, plans", bodies: "Cabinet × 5, Drawers × 3, Pod × 4")
+        ExportRow(process: "laser", title: "Laser · 1 part · DXF", bodies: "Pod face")
+        ExportRow(process: "print", title: "Print · 3 parts · 3MF", bodies: "Enclosure, Enclosure lid, Collet rack")
+        ExportRow(process: "", title: "Electronics · wiring list", bodies: "Wires of the pod and the enclosure")
+      }
+      .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E4")
+      HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Export all", default: true) }
+    } }
+    .padding(.leading, 416).padding(.top, 362)
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    Text("Pod face").font(.headline)
+    FormLayout {
+      FormRow("Process:") { WoodChip(process: "laser") }
+      FormRow("Stock:") { ComboBox(items: ["Acrylic, 1/8 in"], currentText: "Acrylic, 1/8 in") }
+    }
+    Spacer()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Mill (ref)"); Step(label: "Stock"); Step(label: "Cabinet"); Step(label: "Drawers"); Step(label: "Pod"); Step(label: "Enclosure"); RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M620 94.2L718.2 150.9L596.6 221.1L498.4 164.4z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M498.4 310.2L596.6 366.9L596.6 221.1L498.4 164.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M718.2 296.7L596.6 366.9L596.6 221.1L718.2 150.9z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M497.9 309.9L591.5 363.9L591.5 314.2L497.9 260.2z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M535.4 306.7L554.1 317.5" fill="none" stroke="#444" stroke-width="3"/><path d="M497.9 257L591.5 311L591.5 266.7L497.9 212.7z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M535.4 256.5L554.1 267.3" fill="none" stroke="#444" stroke-width="3"/><path d="M497.9 209.5L591.5 263.5L591.5 230L497.9 176z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M535.4 214.3L554.1 225.2" fill="none" stroke="#444" stroke-width="3"/><path d="M624.7 21.3L694.8 61.8L629.4 99.6L559.2 59.1z" fill="#9aa1a8" fill-opacity=".3" stroke="#7b828a" stroke-width="1.3"/><path d="M559.2 145.5L629.4 186L629.4 99.6L559.2 59.1z" fill="#9aa1a8" fill-opacity=".3" stroke="#7b828a" stroke-width="1.3"/><path d="M694.8 148.2L629.4 186L629.4 99.6L694.8 61.8z" fill="#9aa1a8" fill-opacity=".3" stroke="#7b828a" stroke-width="1.3"/><path d="M545.2 121.2L624.7 167.1L596.6 183.3L517.1 137.4z" fill="#eee5d2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M517.1 164.4L596.6 210.3L596.6 183.3L517.1 137.4z" fill="#e5d8bf" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M624.7 194.1L596.6 210.3L596.6 183.3L624.7 167.1z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M521.8 161.7L591.9 202.2L591.9 183.8L521.8 143.3z" fill="#f2c4c4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><circle cx="531.1" cy="157.9" r="4" fill="#d4d9de" stroke="#6b7278"/><circle cx="545.2" cy="166" r="4" fill="#d4d9de" stroke="#6b7278"/><circle cx="559.2" cy="174.1" r="4" fill="#d4d9de" stroke="#6b7278"/><circle cx="573.2" cy="182.2" r="4" fill="#d4d9de" stroke="#6b7278"/><path d="M699.5 188.7L713.5 196.8L666.8 223.8L652.7 215.7z" fill="#c3daf5" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M652.7 258.9L666.8 267L666.8 223.8L652.7 215.7z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><path d="M713.5 240L666.8 267L666.8 223.8L713.5 196.8z" fill="#86b2e2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round"/><g><rect x="585.3" y="113.2" width="18" height="14" rx="2" fill="#5b6570"/><path d="M589.3 113.2v-5a5 5 0 0 1 10 0v5" fill="none" stroke="#5b6570" stroke-width="2.5"/></g></svg>
\ No newline at end of file
```
