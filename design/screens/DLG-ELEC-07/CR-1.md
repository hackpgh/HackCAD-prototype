---
id: DLG-ELEC-07.CR-1
target: DLG-ELEC-07
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: fcc4e167a85c
to: 25aa1752a3ce
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/board.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 648" width="904" height="648" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="648" fill="#f7f8fa"/><rect x="130" y="120" width="590" height="413" fill="#bfe3cb" stroke="#1f6fd0" stroke-width="2" rx="4" /><circle cx="153.6" cy="143.6" r="9.44" fill="#fff" stroke="#6b7278" stroke-width="1.5" /><circle cx="153.6" cy="509.4" r="9.44" fill="#fff" stroke="#6b7278" stroke-width="1.5" /><circle cx="696.4" cy="143.6" r="9.44" fill="#fff" stroke="#6b7278" stroke-width="1.5" /><circle cx="696.4" cy="509.4" r="9.44" fill="#fff" stroke="#6b7278" stroke-width="1.5" /><rect x="649.2" y="202.6" width="82.6" height="70.8" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4" rx="3" /><text x="690.5" y="242" text-anchor="middle" fill="#222" font-weight="600" >Power</text><rect x="649.2" y="379.6" width="82.6" height="70.8" fill="#d4d9de" stroke="#6b7278" stroke-width="1.4" rx="3" /><text x="690.5" y="419" text-anchor="middle" fill="#222" font-weight="600" >USB</text><rect x="646.2" y="376.6" width="88.6" height="76.8" fill="none" stroke="#1f6fd0" stroke-width="2.2" rx="4" /><path d="M726.0 425.0l0 17 4-4 3 7 3-1.4-3-6.6 6 0z" fill="#fff" stroke="#111" stroke-width="1.2" /><path d="M130 569L720 569" stroke="#444" stroke-width="1" fill="none" /><path d="M130 564L130 574" stroke="#444" stroke-width="1" fill="none" /><path d="M720 564L720 574" stroke="#444" stroke-width="1" fill="none" /><rect x="399.92" y="557.6" width="50.16" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="425" y="571.4" text-anchor="middle" fill="#222" font-size="12" >100 mm</text><path d="M94 120L94 533" stroke="#444" stroke-width="1" fill="none" /><path d="M89 120L99 120" stroke="#444" stroke-width="1" fill="none" /><path d="M89 533L99 533" stroke="#444" stroke-width="1" fill="none" /><rect x="72.1" y="315.1" width="43.8" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="94" y="328.9" text-anchor="middle" fill="#222" font-size="12" >70 mm</text><path d="M153.6 96L696.4 96" stroke="#444" stroke-width="1" fill="none" /><path d="M153.6 91L153.6 101" stroke="#444" stroke-width="1" fill="none" /><path d="M696.4 91L696.4 101" stroke="#444" stroke-width="1" fill="none" /><rect x="403.1" y="84.6" width="43.8" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="425" y="98.4" text-anchor="middle" fill="#222" font-size="12" >92 mm</text><path d="M153.6 90L153.6 143.6" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><path d="M696.4 90L696.4 143.6" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><path d="M224.4 143.6L224.4 509.4" stroke="#444" stroke-width="1" fill="none" /><path d="M219.4 143.6L229.4 143.6" stroke="#444" stroke-width="1" fill="none" /><path d="M219.4 509.4L229.4 509.4" stroke="#444" stroke-width="1" fill="none" /><rect x="202.5" y="315.1" width="43.8" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="224.4" y="328.9" text-anchor="middle" fill="#222" font-size="12" >62 mm</text><path d="M153.6 143.6L230.3 143.6" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><path d="M153.6 509.4L230.3 509.4" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><rect x="329.96" y="315.1" width="190.08" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="425" y="328.9" text-anchor="middle" fill="#222" font-size="12" >Controller board · Reference</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,78 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "mill-stand — HackCAD", id: "DLG-ELEC-07", device: .fit, chrome: "none")
+
+WindowAndStates(title: "mill-stand — HackCAD") window: {
+AppWindow(type: "Woodworking", units: "in · 1/32 · stock: 3/4 in birch plywood", selected: "USB port selected", hint: "Click a board edge to add a port") tools: {
+  ToolSets()
+  Separator()
+  ToolButton("Board", checked: true); ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring"); ToolButton("Pin map"); ToolButton("Enclosure"); ToolButton("Design check")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut") }
+    TreeWidgetItem("Pod") { ProcessChip(process: "cut") }
+    TreeWidgetItem("Controller board") { Chip2(text: "Reference", color: .gray, width: 82) }.selected()
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
+} viewport: {
+  BoardPicture(picture: "DLG-ELEC-07/board.svg", height: 648).frame(height: 682)
+} right: {
+  VBoxLayout(spacing: 8) {
+    Label("Reference board").bold()
+    SegmentedControl(items: ["Type measurements", "Board from photo"], selection: "Type measurements")
+    HBoxLayout(spacing: 6) { Label("Size").bold(); Callout(1) }
+    VBoxLayout(spacing: 5) {
+      HBoxLayout(spacing: 5) { Label("Length:"); LineEdit("100 mm"); Label("Width:"); LineEdit("70 mm") }
+      HBoxLayout(spacing: 5) { Label("Thickness:"); LineEdit("1.6 mm") }
+    }
+    .id("E1")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Mounting holes").bold(); Callout(2) }
+    VBoxLayout(spacing: 5) {
+      HBoxLayout(spacing: 5) { Label("Number:"); SpinBox(value: 4); Label("Diameter:"); LineEdit("3.2 mm") }
+      HBoxLayout(spacing: 5) { Label("Spacing:"); LineEdit("92 mm"); Label("×"); LineEdit("62 mm") }
+    }
+    .id("E2")
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Ports").bold(); Callout(3) }
+    TableView(columns: ["Name", "Width", "Height", "Above"], rows: [["Power", "12 mm", "11 mm", "0 mm"], ["USB", "12 mm", "11 mm", "0 mm"]], selection: [1], rowHeaders: false).id("E3")
+    Text("Above = height above the board").font(.caption).foregroundStyle(.secondary)
+    Separator()
+    HBoxLayout(spacing: 6) { Label("Tallest part").bold(); Callout(4) }
+    HBoxLayout(spacing: 5) { Label("Above:"); LineEdit("14 mm"); Label("Below:"); LineEdit("2 mm") }.id("E4")
+    Spacer()
+    OkCancel()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Labels"); Step(label: "Wiring"); Step(label: "Board (ref) · preview", state: "active")
+  RollbackBar()
+}
+} states: {
+  OtherState(when: "The page Board from photo", width: 860) {
+    HStack(alignment: .top, spacing: 16) {
+      Image("DLG-ELEC-07/photo.svg").resizable().frame(width: 470, height: 270).id("E6")
+      VBoxLayout(spacing: 9) {
+        HBoxLayout(spacing: 6) {
+          VBoxLayout(spacing: 6) {
+            Text("Take the photo from straight above, with a ruler beside the board.")
+            HBoxLayout(spacing: 6) { LineEdit("controller.jpg"); PushButton("Browse…") }
+          }
+          .id("E5")
+          Callout(5)
+        }
+        HBoxLayout(spacing: 6) { Label("Ruler line:"); LineEdit("100 mm") }
+        HBoxLayout(spacing: 6) { Label("Trace:"); HBoxLayout(spacing: 2) { PushButton("Outline", checked: true); PushButton("Hole"); PushButton("Port") }.id("E7"); Callout(7); Spacer() }
+        Separator()
+        Text("You traced 98.6 mm. Type the real length.")
+        HBoxLayout(spacing: 6) { Label("True size:"); LineEdit("100 mm").state(.focused).id("E8"); Callout(8) }
+        CheckBox("Keep the photo")
+      }
+      .frame(maxWidth: .infinity)
+    }
+  }
+}
--- /dev/null
+++ b/photo.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 470 270" width="470" height="270" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="470" height="270" fill="#b08d62"/><path d="M0 20q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><path d="M0 58q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><path d="M0 96q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><path d="M0 134q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><path d="M0 172q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><path d="M0 210q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><path d="M0 248q120 -8 240 2t230 -4" fill="none" stroke="#a07c50" stroke-width="1.4" /><g transform="rotate(-1.2 230 120)"><rect x="70" y="24" width="270" height="178" fill="#2f7a4d" stroke="#173d27" stroke-width="1" rx="4" /><circle cx="84" cy="38" r="6" fill="#b08d62" stroke="#d9b36a" stroke-width="3" /><circle cx="84" cy="188" r="6" fill="#b08d62" stroke="#d9b36a" stroke-width="3" /><circle cx="326" cy="38" r="6" fill="#b08d62" stroke="#d9b36a" stroke-width="3" /><circle cx="326" cy="188" r="6" fill="#b08d62" stroke="#d9b36a" stroke-width="3" /><rect x="296" y="60" width="56" height="36" fill="#8f979e" stroke="#555" stroke-width="1.3" /><rect x="304" y="132" width="48" height="34" fill="#8f979e" stroke="#555" stroke-width="1.3" /><rect x="110" y="50" width="34" height="34" fill="#23282e" stroke="#111" stroke-width="1" rx="2" /><rect x="160" y="50" width="34" height="34" fill="#23282e" stroke="#111" stroke-width="1" rx="2" /><rect x="210" y="50" width="34" height="34" fill="#23282e" stroke="#111" stroke-width="1" rx="2" /><rect x="130" y="120" width="56" height="56" fill="#1c2126" stroke="#111" stroke-width="1" rx="2" /><circle cx="240" cy="150" r="16" fill="#c9ced4" stroke="#555" stroke-width="1.3" /><circle cx="270" cy="110" r="12" fill="#c9ced4" stroke="#555" stroke-width="1.3" /></g><rect x="70" y="20" width="274" height="186" fill="none" stroke="#1f6fd0" stroke-width="2.4" rx="3" stroke-dasharray="8 4"/><rect x="66" y="16" width="8" height="8" fill="#fff" stroke="#1f6fd0" stroke-width="1.6" /><rect x="66" y="202" width="8" height="8" fill="#fff" stroke="#1f6fd0" stroke-width="1.6" /><rect x="340" y="16" width="8" height="8" fill="#fff" stroke="#1f6fd0" stroke-width="1.6" /><rect x="340" y="202" width="8" height="8" fill="#fff" stroke="#1f6fd0" stroke-width="1.6" /><circle cx="82.3" cy="41" r="8" fill="none" stroke="#1f6fd0" stroke-width="2" /><circle cx="324.3" cy="36" r="8" fill="none" stroke="#1f6fd0" stroke-width="2" /><rect x="296" y="58" width="58" height="38" fill="none" stroke="#1f6fd0" stroke-width="2" /><rect x="20" y="218" width="430" height="38" fill="#e9d9a8" stroke="#8a7440" stroke-width="1.2" rx="2" /><path d="M30 218L30 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M43.5 218L43.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M57 218L57 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M70.5 218L70.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M84 218L84 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M97.5 218L97.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M111 218L111 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M124.5 218L124.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M138 218L138 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M151.5 218L151.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M165 218L165 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M178.5 218L178.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M192 218L192 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M205.5 218L205.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M219 218L219 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M232.5 218L232.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M246 218L246 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M259.5 218L259.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M273 218L273 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M286.5 218L286.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M300 218L300 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M313.5 218L313.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M327 218L327 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M340.5 218L340.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M354 218L354 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M367.5 218L367.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M381 218L381 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M394.5 218L394.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M408 218L408 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M421.5 218L421.5 226" stroke="#4a3d1c" stroke-width="1" fill="none" /><path d="M435 218L435 232" stroke="#4a3d1c" stroke-width="1" fill="none" /><text x="36" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >0</text><text x="84" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >20</text><text x="138" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >40</text><text x="192" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >60</text><text x="246" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >80</text><text x="300" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >100</text><text x="354" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >120</text><text x="408" y="246" text-anchor="middle" fill="#4a3d1c" font-size="9" >140</text><path d="M57 226L327 226" stroke="#1f6fd0" stroke-width="3" fill="none" /><circle cx="57" cy="226" r="6" fill="#fff" stroke="#1f6fd0" stroke-width="2.4" /><circle cx="327" cy="226" r="6" fill="#fff" stroke="#1f6fd0" stroke-width="2.4" /><rect x="166.92" y="248.6" width="50.16" height="19.2" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" rx="3" /><text x="192" y="262.4" text-anchor="middle" fill="#1f6fd0" font-size="12" >100 mm</text><circle cx="434" cy="238" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="434" y="242.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">6</text><rect x="180.595" y="1.55" width="52.81" height="17.6" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" rx="3" /><text x="207" y="14.2" text-anchor="middle" fill="#1f6fd0" font-size="11" >98.6 mm</text></svg>
\ No newline at end of file
```
