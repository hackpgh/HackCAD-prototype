---
id: SCR-PARAM-03.CR-1
target: SCR-PARAM-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 1f7d87da0d1f
to: 9287ebb457ac
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/bits.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="112" height="72" fill="#f1f3f5"/><path d="M47.8 26.1L79.0 44.1L64.2 52.6L33.0 34.6z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M47.8 26.1L33.0 34.6L33.0 25.6L47.8 17.1z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M47.8 26.1L79.0 44.1L79.0 35.1L47.8 17.1z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M63.8 35.3L49.0 43.9L49.0 36.2L63.8 27.7z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M63.0 27.2L63.8 27.7L49.0 36.2L48.2 35.8z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M80.6 45.0L64.2 54.4L64.2 44.5L80.6 35.1z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M31.4 35.5L64.2 54.4L64.2 44.5L31.4 25.6z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M78.6 46.6L64.6 54.7L64.6 54.2L80.2 45.2z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M33.4 37.1L47.4 45.2L47.4 44.8L31.8 35.8z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M49.8 46.6L63.8 54.7L63.8 54.2L48.2 45.2z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M47.8 16.2L80.6 35.1L64.2 44.5L31.4 25.6zM47.8 17.1L33.0 25.6L64.2 43.6L79.0 35.1z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" fill-rule="evenodd"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/drivers.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="112" height="72" fill="#f1f3f5"/><path d="M39.6 26.1L87.2 53.5L72.4 62.1L24.8 34.6z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M39.6 26.1L24.8 34.6L24.8 16.2L39.6 7.6z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M39.6 26.1L87.2 53.5L87.2 35.1L39.6 7.6z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M88.7 54.4L72.4 63.9L72.4 44.5L88.7 35.1z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M23.3 35.5L72.4 63.9L72.4 44.5L23.3 16.2z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M86.8 56.0L72.8 64.1L72.8 63.7L88.3 54.7z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M25.2 37.1L39.2 45.2L39.2 44.8L23.7 35.8z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M41.6 46.6L55.6 54.7L55.6 54.2L40.0 45.2z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M57.9 56.0L72.0 64.1L72.0 63.7L56.4 54.7z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M39.6 6.7L88.7 35.1L72.4 44.5L23.3 16.2zM39.6 7.6L24.8 16.2L72.4 43.6L87.2 35.1z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" fill-rule="evenodd"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,70 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "bit-bins — HackCAD", id: "SCR-PARAM-03", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", selected: "4 variants", hint: "Tick the parameters to vary") tools: {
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
+    Viewport(picture: "SCR-PARAM-03/viewport.svg", cube: "shared/cube-iso.svg")
+    At(x: 12, y: 322) { FloatPanel(width: 880) {
+      HStack(spacing: 8) {
+        Text("Parameters").font(.headline)
+        TabBar(items: ["Values", "Variants"], selection: "Variants")
+      }
+      HStack(spacing: 10) {
+        Text("Columns to vary")
+        HStack(spacing: 10) {
+          CheckBox("grid"); CheckBox("unit_h"); CheckBox("units_x", checked: true); CheckBox("units_y", checked: true); CheckBox("units_h", checked: true)
+          CheckBox("wall"); CheckBox("dividers", checked: true); CheckBox("magnets", checked: true); CheckBox("plate_x"); CheckBox("plate_y")
+        }
+        .id("E1")
+        Callout(1)
+      }
+      VStack(alignment: .leading, spacing: 0) {
+        HStack(spacing: 8) {
+          Text("Name").bold().padding(.leading, 64).frame(width: 128, alignment: .leading)
+          ForEach(["units_x", "units_y", "units_h", "dividers"]) { c in Text(c).bold().frame(width: 64, alignment: .leading) }
+          Text("magnets").bold().frame(width: 70, alignment: .leading)
+          Text("Quantity").bold().frame(width: 64, alignment: .leading)
+          Text("Status").bold()
+        }
+        .padding(6)
+        Divider()
+        VariantRow(picture: "SCR-PARAM-03/screws.svg", name: "Screws", sizes: ["1", "1", "3", "0"], magnets: "Yes", quantity: "2") { Text("✓").bold().foregroundStyle(.green).id("E5"); Callout(5) }
+        HStack(spacing: 0) { VariantRow(picture: "SCR-PARAM-03/bits.svg", name: "Bits", sizes: ["2", "1", "3", "1"], magnets: "Yes", quantity: "2") { Text("✓").bold().foregroundStyle(.green); Callout(2) } }.background(.blue.opacity(0.18)).id("E2")
+        VariantRow(picture: "SCR-PARAM-03/drivers.svg", name: "Drivers", sizes: ["3", "1", "6", "0"], magnets: "Yes", quantity: "1") { Text("✓").bold().foregroundStyle(.green) }
+        VariantRow(picture: "SCR-PARAM-03/tools.svg", name: "Tools", sizes: ["3", "2", "6", "2"], magnets: "Yes", quantity: "1", bad: true) { Text("⚠ Divider 2 runs into a magnet hole").foregroundStyle(.red) }
+      }
+      .frame(width: 856).background(.surface).border(.separator)
+      HStack(spacing: 8) {
+        PushButton("+ Add variant").id("E3"); Callout(3)
+        PushButton("Show all", checked: true).id("E4"); Callout(4)
+        Spacer()
+        Link("Export ▸ Batch", destination: "#").id("E6"); Callout(6)
+        PushButton("Done", default: true)
+      }
+    } }
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout { Text("Select something to see its settings").foregroundStyle(.secondary); Spacer() }.padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Extrude 2"); Step(label: "Magnet holes")
+  RollbackBar()
+}
--- /dev/null
+++ b/screws.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="112" height="72" fill="#f1f3f5"/><path d="M56.0 30.8L70.8 39.4L56.0 47.9L41.2 39.4z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M56.0 30.8L41.2 39.4L41.2 30.4L56.0 21.8z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M56.0 30.8L70.8 39.4L70.8 30.4L56.0 21.8z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M72.4 40.3L56.0 49.7L56.0 39.8L72.4 30.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M39.6 40.3L56.0 49.7L56.0 39.8L39.6 30.4z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M70.4 41.8L56.4 50.0L56.4 49.5L72.0 40.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M41.6 41.8L55.6 50.0L55.6 49.5L40.0 40.5z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M56.0 20.9L72.4 30.4L56.0 39.8L39.6 30.4zM56.0 21.8L41.2 30.4L56.0 38.9L70.8 30.4z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" fill-rule="evenodd"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/tools.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 72" width="112" height="72" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="112" height="72" fill="#f1f3f5"/><path d="M47.8 21.4L95.4 48.8L64.2 66.8L16.6 39.4z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M47.8 21.4L16.6 39.4L16.6 20.9L47.8 2.9z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M47.8 21.4L95.4 48.8L95.4 30.4L47.8 2.9z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M63.8 30.6L32.6 48.6L32.6 31.5L63.8 13.5z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M63.0 13.1L63.8 13.5L32.6 31.5L31.8 31.1z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M80.2 40.0L49.0 58.1L49.0 41.0L80.2 22.9z" fill="#aecff2" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M79.4 22.5L80.2 22.9L49.0 41.0L48.2 40.5z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M96.9 49.7L64.2 68.6L64.2 49.3L96.9 30.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M15.1 40.3L64.2 68.6L64.2 49.3L15.1 20.9z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M95.0 51.3L80.9 59.4L80.9 59.0L96.5 49.9z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M78.6 60.8L64.6 68.8L64.6 68.4L80.2 59.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M17.0 41.9L31.1 50.0L31.1 49.5L15.5 40.5z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M33.4 51.3L47.4 59.4L47.4 59.0L31.8 49.9z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M49.8 60.8L63.8 68.8L63.8 68.4L48.2 59.4z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.2" stroke-linejoin="round" /><path d="M47.8 2.0L96.9 30.4L64.2 49.3L15.1 20.9zM47.8 2.9L16.6 20.9L64.2 48.4L95.4 30.4z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.2" fill-rule="evenodd"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M83.3 245.5L126.1 270.2L83.3 294.9L40.5 270.2z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M83.3 245.5L40.5 270.2L40.5 244.2L83.3 219.5z" fill="#aecff2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M83.3 245.5L126.1 270.2L126.1 244.2L83.3 219.5z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M130.6 272.8L83.3 300.1L83.3 271.5L130.6 244.2z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M36.0 272.8L83.3 300.1L83.3 271.5L36.0 244.2z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M124.9 277.4L84.4 300.8L84.4 299.5L129.4 273.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M41.6 277.4L82.2 300.8L82.2 299.5L37.1 273.5z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M83.3 216.9L130.6 244.2L83.3 271.5L36.0 244.2zM83.3 219.5L40.5 244.2L83.3 268.9L126.1 244.2z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.3" fill-rule="evenodd"/><rect x="34.2" y="184.9" width="98.2" height="22" rx="3" fill="#fff" stroke="none"/><text x="83.28498704663036" y="200.9" text-anchor="middle" fill="#222" font-size="13">Screws 1×1×3</text><path d="M219.9 218.2L309.9 270.2L267.1 294.9L177.1 242.9z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M219.9 218.2L177.1 242.9L177.1 216.9L219.9 192.2z" fill="#aecff2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M219.9 218.2L309.9 270.2L309.9 244.2L219.9 192.2z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M266.0 244.8L223.2 269.6L223.2 247.5L266.0 222.8z" fill="#aecff2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M263.8 221.4L266.0 222.8L223.2 247.5L221.0 246.2z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M314.4 272.8L267.1 300.1L267.1 271.5L314.4 244.2z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M172.6 245.5L267.1 300.1L267.1 271.5L172.6 216.9z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M308.8 277.4L268.3 300.8L268.3 299.5L313.3 273.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M178.2 250.0L218.7 273.4L218.7 272.2L173.7 246.1z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M225.5 277.4L266.0 300.8L266.0 299.5L221.0 273.5z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M219.9 189.6L314.4 244.2L267.1 271.5L172.6 216.9zM219.9 192.2L177.1 216.9L267.1 268.9L309.9 244.2z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.3" fill-rule="evenodd"/><rect x="201.4" y="157.6" width="84.2" height="22" rx="3" fill="#fff" stroke="none"/><text x="243.49745466320627" y="173.6" text-anchor="middle" fill="#222" font-size="13">Bits 2×1×3</text><path d="M403.7 190.9L541.1 270.2L498.3 294.9L360.9 215.6z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M403.7 190.9L360.9 215.6L360.9 162.3L403.7 137.6z" fill="#aecff2" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M403.7 190.9L541.1 270.2L541.1 216.9L403.7 137.6z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M545.6 272.8L498.3 300.1L498.3 244.2L545.6 216.9z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M356.4 218.2L498.3 300.1L498.3 244.2L356.4 162.3z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M539.9 277.4L499.4 300.8L499.4 299.5L544.4 273.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M362.1 222.8L402.6 246.2L402.6 244.8L357.6 218.8z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M409.3 250.1L449.9 273.5L449.9 272.2L404.8 246.2z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M456.6 277.4L497.2 300.8L497.2 299.5L452.1 273.5z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M403.7 135.0L545.6 216.9L498.3 244.2L356.4 162.3zM403.7 137.6L360.9 162.3L498.3 241.6L541.1 216.9z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.3" fill-rule="evenodd"/><rect x="398.4" y="103.0" width="105.3" height="22" rx="3" fill="#fff" stroke="none"/><text x="450.99490932641254" y="119.0" text-anchor="middle" fill="#222" font-size="13">Drivers 3×1×6</text><path d="M682.1 163.6L819.5 242.9L729.4 294.9L592.1 215.6z" fill="#b9d5f4" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M682.1 163.6L592.1 215.6L592.1 162.3L682.1 110.3z" fill="#aecff2" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M682.1 163.6L819.5 242.9L819.5 189.6L682.1 110.3z" fill="#93bbe8" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M728.3 190.2L638.2 242.2L638.2 192.8L728.3 140.8z" fill="#aecff2" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M726.0 139.5L728.3 140.8L638.2 192.8L636.0 191.5z" fill="#c4dcf6" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M775.6 217.6L685.5 269.6L685.5 220.2L775.6 168.2z" fill="#aecff2" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M773.3 166.8L775.6 168.2L685.5 220.2L683.3 218.8z" fill="#c4dcf6" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M824.0 245.5L729.4 300.1L729.4 244.2L824.0 189.6z" fill="#9cc3ee" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M587.6 218.2L729.4 300.1L729.4 244.2L587.6 162.3z" fill="#86b3e4" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M818.4 250.1L777.8 273.4L777.8 272.2L822.9 246.2z" fill="#9cc3ee" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M771.1 277.4L730.5 300.8L730.5 299.5L775.6 273.5z" fill="#9cc3ee" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M593.2 222.8L633.7 246.2L633.7 244.8L588.7 218.8z" fill="#86b3e4" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M640.5 250.1L681.0 273.4L681.0 272.2L636.0 246.2z" fill="#86b3e4" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M687.8 277.4L728.3 300.8L728.3 299.5L683.3 273.5z" fill="#86b3e4" stroke="#c62828" stroke-width="1.3" stroke-linejoin="round" /><path d="M682.1 107.7L824.0 189.6L729.4 244.2L587.6 162.3zM682.1 110.3L592.1 162.3L729.4 241.6L819.5 189.6z" fill="#c4dcf6" stroke="#c62828" stroke-width="1.3" fill-rule="evenodd"/><rect x="615.8" y="75.7" width="120" height="22" rx="3" fill="#fff" stroke="#c62828"/><text x="685.8" y="91.7" text-anchor="middle" fill="#c62828">Tools 3×2×6</text><path d="M622.8 93.7l8-14 8 14z" fill="#c62828"/><text x="630.8" y="92.2" text-anchor="middle" fill="#fff" font-size="10" font-weight="600">!</text></svg>
\ No newline at end of file
```
