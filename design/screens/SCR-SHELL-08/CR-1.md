---
id: SCR-SHELL-08.CR-1
target: SCR-SHELL-08
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: ba5835505c57
to: 17938095da48
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,73 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/help"
+@Screen(title: "retro handheld — HackCAD", id: "SCR-SHELL-08", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "Electronics", saved: "Saved", units: "mm · 0.01", hint: "Click the first corner") tools: {
+  ToolButton("Line"); ToolButton("Rectangle", checked: true); ToolButton("Circle"); ToolButton("Arc"); ToolButton("Slot"); ToolButton("Polygon"); ToolButton("Ellipse"); ToolButton("Spline"); ToolButton("Text")
+  Separator()
+  ToolButton("Project"); ToolButton("Offset"); ToolButton("Trim"); ToolButton("Fillet"); ToolButton("Mirror"); ToolButton("Sketch pattern"); ToolButton("Construction")
+  Separator()
+  ToolButton("Dimension"); ToolButton("Constrain ▾")
+  Spacer()
+  PushButton("✓ Finish sketch").border(.green)
+} left: {
+  Label("Model tree")
+  TabWidget(selection: "Parts") {
+    Tab("Parts") {
+      TreeWidget {
+        TreeWidgetItem("Case, front shell") { ProcessChip(process: "print") }
+        TreeWidgetItem("Case, back shell") { ProcessChip(process: "print") }
+        TreeWidgetItem("Main board", expanded: true) { TreeWidgetItem("Board outline").selected() }
+        TreeWidgetItem("Display") { ProcessChip(process: "bought") }
+        TreeWidgetItem("Pi Zero") { ProcessChip(process: "bought") }
+        TreeWidgetItem("LiPo") { ProcessChip(process: "bought") }
+      }
+    }
+    Tab("Sketches") { Label("") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Modules"); ListWidgetItem("Connectors"); ListWidgetItem("Hardware") }
+} viewport: {
+  ZStack(alignment: .topLeading) {
+    Viewport(picture: "SCR-SHELL-08/viewport.svg")
+    At(x: 452, y: 424) {
+      VStack(alignment: .trailing, spacing: 8) {
+        VStack(alignment: .leading, spacing: 7) {
+          VStack(alignment: .leading, spacing: 5) {
+            HStack(spacing: 8) { Text("References").bold(); Callout(2) }
+            HStack(spacing: 6) {
+              VStack(alignment: .leading, spacing: 1) { Text("Case openings"); Text("Case, front shell · linked").font(.caption).foregroundStyle(.secondary) }
+              Spacer()
+              HStack(spacing: 4) { PushButton("", systemImage: "eye"); PushButton("Copy into sketch"); PushButton("Remove") }.id("E3"); Callout(3)
+            }
+            HStack(spacing: 6) {
+              VStack(alignment: .leading, spacing: 1) { Text("Button grid"); Text("Case, front shell · linked").font(.caption).foregroundStyle(.secondary) }
+              Spacer()
+              HStack(spacing: 4) { PushButton("", systemImage: "eye"); PushButton("Copy into sketch"); PushButton("Remove") }.padding(.trailing, 30)
+            }
+          }
+          .id("E2").ref("F-VIEW-5.AC2")
+          Separator()
+          HStack(spacing: 8) { Text("Free parts").bold(); Link("Pi Zero", destination: "#"); Link("LiPo", destination: "#"); Callout(4) }.id("E4").ref("F-VIEW-5.AC3")
+          Separator()
+          HStack(spacing: 8) { Text("Parts in front are see-through").id("E5").ref("F-VIEW-4.AC1"); Callout(5) }
+        }
+        .padding(8).frame(width: 440).background(.surface).border(.separator).cornerRadius(4)
+        HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-08/pill.svg").resizable().frame(width: 112, height: 28).id("E1").ref("F-VIEW-5.AC1") }
+      }
+    }
+  }
+  .frame(maxWidth: .infinity, maxHeight: .infinity)
+} right: {
+  Label("Properties")
+  VBoxLayout(spacing: 10) {
+    FormLayout { FormRow("Width:") { LineEdit("") }; FormRow("Height:") { LineEdit("") } }
+    Spacer()
+    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Front shell"); Step(label: "Back shell"); Step(label: "Board outline", state: "active"); RollbackBar()
+}
--- /dev/null
+++ b/pill.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 112 28" width="112" height="28" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect x="1.5" y="1.5" width="109" height="25" rx="12.5" fill="#fff" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="5 3"/><text x="56" y="18.5" text-anchor="middle" fill="#5b21b6">2 REF · 2 free</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/viewport.svg
@@ -0,0 +1,17 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/>
+<g stroke="#e6e9ed"><path d="M22 0v682"/><path d="M62 0v682"/><path d="M102 0v682"/><path d="M142 0v682"/><path d="M182 0v682"/><path d="M222 0v682"/><path d="M262 0v682"/><path d="M302 0v682"/><path d="M342 0v682"/><path d="M382 0v682"/><path d="M422 0v682"/><path d="M462 0v682"/><path d="M502 0v682"/><path d="M542 0v682"/><path d="M582 0v682"/><path d="M622 0v682"/><path d="M662 0v682"/><path d="M702 0v682"/><path d="M742 0v682"/><path d="M782 0v682"/><path d="M822 0v682"/><path d="M862 0v682"/><path d="M902 0v682"/><path d="M0 21h904"/><path d="M0 61h904"/><path d="M0 101h904"/><path d="M0 141h904"/><path d="M0 181h904"/><path d="M0 221h904"/><path d="M0 261h904"/><path d="M0 301h904"/><path d="M0 341h904"/><path d="M0 381h904"/><path d="M0 421h904"/><path d="M0 461h904"/><path d="M0 501h904"/><path d="M0 541h904"/><path d="M0 581h904"/><path d="M0 621h904"/><path d="M0 661h904"/></g>
+<rect x="130" y="110" width="620" height="290" rx="90" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/>
+<rect x="156" y="134" width="568" height="242" rx="72" fill="none" stroke="#222" stroke-width="2"/>
+<rect x="322" y="166" width="232" height="152" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/>
+<rect x="336" y="180" width="204" height="124" fill="#e8eef5" stroke="#222" stroke-width="1.6"/><text x="438" y="246" text-anchor="middle" fill="#222">Display</text>
+<rect x="194" y="206" width="70" height="70" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/>
+<rect x="204" y="216" width="50" height="50" fill="#e6e8ea" stroke="#222" stroke-width="1.6"/><text x="229" y="296" text-anchor="middle" fill="#222">D-pad</text>
+<circle cx="634" cy="210" r="15" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/><circle cx="634" cy="210" r="10" fill="#e6e8ea" stroke="#222" stroke-width="1.5"/>
+<circle cx="634" cy="270" r="15" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/><circle cx="634" cy="270" r="10" fill="#e6e8ea" stroke="#222" stroke-width="1.5"/>
+<circle cx="604" cy="240" r="15" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/><circle cx="604" cy="240" r="10" fill="#e6e8ea" stroke="#222" stroke-width="1.5"/>
+<circle cx="664" cy="240" r="15" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="7 4" fill="none"/><circle cx="664" cy="240" r="10" fill="#e6e8ea" stroke="#222" stroke-width="1.5"/>
+<text x="634" y="306" text-anchor="middle" fill="#222">Buttons</text>
+<rect x="262" y="328" width="120" height="36" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><text x="322" y="351" text-anchor="middle" fill="#1f6fd0">Pi Zero (free)</text>
+<rect x="420" y="328" width="110" height="36" fill="none" stroke="#1f6fd0" stroke-width="1.8" stroke-dasharray="6 4"/><text x="475" y="351" text-anchor="middle" fill="#1f6fd0">LiPo (free)</text>
+<g fill="#7c3aed" font-size="12"><text x="196" y="102">REF Case openings</text><text x="576" y="180">REF Button grid</text></g>
+</svg>
\ No newline at end of file
```
