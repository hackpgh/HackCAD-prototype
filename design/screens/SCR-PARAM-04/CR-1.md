---
id: SCR-PARAM-04.CR-1
target: SCR-PARAM-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 443dd5b35b10
to: 50c5d5dcfa5e
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/magnets.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 22 18" width="22" height="18"><rect x="1" y="1" width="20" height="16" rx="3" fill="#d4d9de" stroke="#8a9299"/><g fill="#8a9299"><circle cx="6" cy="5.5" r="2"/><circle cx="16" cy="5.5" r="2"/><circle cx="6" cy="12.5" r="2"/><circle cx="16" cy="12.5" r="2"/></g></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,67 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "bit-bins — HackCAD", id: "SCR-PARAM-04", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01 · printer: Prusa MK4", selected: "Magnet holes", hint: "Every feature panel has a Condition row") tools: {
+  PrintTools()
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
+        TreeWidgetItem("Bin", expanded: true) {
+          ProcessChip(process: "print")
+          TreeWidgetItem("Body + shell")
+          TreeWidgetItem("Dividers")
+          TreeWidgetItem("Magnet holes").selected()
+        }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Image("SCR-PARAM-04/viewport.svg").resizable().frame(width: 904, height: 682)
+    At(x: 160, y: 520) { Popup(width: 170) {
+      Text("Edit"); Text("Rename"); Text("Suppress")
+      HStack(spacing: 8) { Text("Only when").bold().id("E4"); Callout(4) }
+      Text("Roll back to here"); Text("Delete")
+    } }
+    At(x: 344, y: 640) { Popup(width: 220) { Text("Off: only when magnets = yes") } }
+  }
+} right: {
+  Label("Properties")
+  VBoxLayout(alignment: .leading, spacing: 10) {
+    Text("Magnet holes").bold()
+    FormLayout {
+      FormRow("Insert as:") { ComboBox(items: ["Footprint"], currentText: "Footprint") }
+      FormRow("Fit:") { ComboBox(items: ["Press"], currentText: "Press") }
+      FormRow("Pattern:") { ComboBox(items: ["4 per foot"], currentText: "4 per foot") }
+    }
+    Separator()
+    HStack(spacing: 8) { Text("Off at the moment").foregroundStyle(.secondary) }
+    VStack(alignment: .leading, spacing: 0) {
+      HStack(spacing: 8) { HStack(spacing: 8) { Label("Only when:"); ComboBox(items: ["Always", "magnets = yes", "magnets = no"], currentText: "magnets = yes").state(.focused).frame(width: 150) }.id("E1"); Callout(1) }
+      HStack(alignment: .bottom, spacing: 8) {
+        Text("").frame(width: 63)
+        VStack(alignment: .leading, spacing: 8) {
+          Text("Always"); Text("✓ magnets = yes").bold(); Text("magnets = no"); Divider(); Text("New yes/no parameter").id("E2")
+        }
+        .padding(6).frame(width: 150, alignment: .leading).background(.surface).border(.gray).shadow(radius: 4)
+        Callout(2)
+      }
+    }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Dividers")
+  HStack(spacing: 5) { Image("SCR-PARAM-04/magnets.svg").frame(width: 22, height: 18); Text("Magnet holes").foregroundStyle(.gray) }.padding(.horizontal, 6).id("E3"); Callout(3)
+  RollbackBar()
+}
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><rect x="196" y="186" width="512" height="256" rx="10" fill="#86b3e4" stroke="#6b7278" stroke-width="1.3"/><rect x="204" y="194" width="244" height="240" rx="18" fill="#aecff2" stroke="#6b7278" stroke-width="1.3"/><rect x="216" y="206" width="220" height="216" rx="12" fill="#b9d5f4" stroke="#6b7278" stroke-width="1"/><rect x="456" y="194" width="244" height="240" rx="18" fill="#aecff2" stroke="#6b7278" stroke-width="1.3"/><rect x="468" y="206" width="220" height="216" rx="12" fill="#b9d5f4" stroke="#6b7278" stroke-width="1"/><g stroke="#444" fill="none"><path d="M196 142v36M708 142v36M196 150h512"/></g><rect x="416" y="139" width="72" height="22" rx="3" fill="#fff"/><text x="452" y="154" text-anchor="middle" fill="#222">83.5 mm</text><g transform="translate(830 10)"><path d="M6 20l12-12h40v36L46 56H6z" fill="#d9dde2" stroke="#7b828a"/><path d="M6 20h40v36H6z" fill="#f3f5f7" stroke="#7b828a"/><path d="M46 20l12-12" stroke="#7b828a"/><text x="26" y="42" text-anchor="middle" fill="#222" font-size="10">Bottom</text></g></svg>
\ No newline at end of file
```
