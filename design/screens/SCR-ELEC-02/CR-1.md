---
id: SCR-ELEC-02.CR-1
target: SCR-ELEC-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 7f4a29f4b342
to: 926de351b013
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/board.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 592" width="904" height="592" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="592" fill="#f7f8fa"/><defs><pattern id="h" width="7" height="7" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="7" height="7" fill="#c62828" fill-opacity=".18"/><path d="M0 0v7" stroke="#c62828" stroke-width="3"/></pattern></defs><rect x="46" y="87" width="812" height="350" fill="none" stroke="#7c3aed" stroke-width="1.8" rx="94.5" stroke-dasharray="9 5"/><rect x="67" y="108" width="770" height="308" fill="#bfe3cb" stroke="#6b7278" stroke-width="1.6" rx="77.0" /><circle cx="102" cy="143" r="6.3" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="102" cy="381" r="6.3" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="802" cy="143" r="6.3" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="802" cy="381" r="6.3" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><path d="M144 279.5L376.4 279.5L376.4 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M175.5 311L196.5 290L385.3 290L385.3 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M112.5 311L130 328.5L172 328.5L200 300.5L394.2 300.5L394.2 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M144 342.5L179 342.5L210.5 311L403.1 311L403.1 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M760 195.5L718 195.5L697 216.5L697 279.5L527.6 279.5L527.6 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M728.5 227L707.5 248L707.5 290L518.7 290L518.7 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M791.5 227L774 244.5L739 244.5L718 265.5L718 300.5L509.8 300.5L509.8 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M760 258.5L728.5 290L728.5 311L683 311L676 304.7L606 304.7L599 311L500.9 311L500.9 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M774 367L774 353L742.5 321.5L492 321.5L492 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M718 367L683 332L483.1 332L483.1 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M452 388L452 349.5L447.6 342.5L447.6 238.6" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M154.5 353L186 367L438.7 367" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M465.3 367L669 367L683 381L704 381" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M151 174.5L277 174.5" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M151 188.5L277 188.5" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><rect x="338.25" y="199" width="227.5" height="105" fill="none" stroke="#4a5058" stroke-width="1.2" stroke-dasharray="6 4"/><circle cx="367.545" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="367.545" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="376.435" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="376.435" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="385.325" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="385.325" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="394.215" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="394.215" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="403.105" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="403.105" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="411.995" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="411.995" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="420.885" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="420.885" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="429.775" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="429.775" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="438.665" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="438.665" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="447.555" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="447.555" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="456.445" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="456.445" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="465.335" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="465.335" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="474.225" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="474.225" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="483.115" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="483.115" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="492.005" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="492.005" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="500.895" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="500.895" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="509.785" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="509.785" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="518.675" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="518.675" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="527.565" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="527.565" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="536.455" cy="229.45" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><circle cx="536.455" cy="238.55" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.6" /><text x="469.5" y="218.6" text-anchor="middle" fill="#333" >Pi Zero 2 W (bottom side)</text><rect x="133.5" y="269" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="144" cy="279.5" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="102" y="300.5" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="112.5" cy="311" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="165" y="300.5" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="175.5" cy="311" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="133.5" y="332" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="144" cy="342.5" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="749.5" y="185" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="760" cy="195.5" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="718" y="216.5" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="728.5" cy="227" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="781" y="216.5" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="791.5" cy="227" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="749.5" y="248" width="21" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><circle cx="760" cy="258.5" r="5.95" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="707.5" y="361.75" width="21" height="12.25" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><rect x="763.5" y="361.75" width="21" height="12.25" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><rect x="98.5" y="153.5" width="63" height="63" fill="#4a5058" stroke="#222" stroke-width="1" rx="2" /><circle cx="130" cy="185" r="24.5" fill="#a9b0b7" stroke="#222" stroke-width="1.3" /><rect x="291" y="97.5" width="56" height="49" fill="#c9ced4" stroke="#6b7278" stroke-width="1.2" rx="2" /><text x="319" y="125.5" text-anchor="middle" fill="#222" font-size="11" >microSD</text><rect x="578" y="101" width="42" height="21" fill="#4a5058" stroke="#222" stroke-width="1" rx="1" /><text x="630.5" y="129" text-anchor="start" fill="#222" font-size="11" >power</text><rect x="420.5" y="391.5" width="63" height="31.5" fill="#4a5058" stroke="#222" stroke-width="1.2" rx="2" /><text x="452" y="411.1" text-anchor="middle" fill="#fff" font-size="11" >USB-C</text><rect x="263" y="136" width="378" height="226.8" fill="none" stroke="#7c3aed" stroke-width="1.6" stroke-dasharray="9 5"/><path d="M599 122L599 153.5L354 153.5L354 199L319 199" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><path d="M319 171L361 171L385.3 195.5L385.3 229.4" fill="none" stroke="#c4782f" stroke-width="2.4" stroke-linejoin="round" stroke-linecap="round" /><rect x="242" y="206" width="45.5" height="42" fill="none" stroke="#7b828a" stroke-width="1.2" rx="2" stroke-dasharray="3 3" opacity=".8"/><rect x="273.5" y="160.5" width="49" height="49" fill="#5a4b8a" stroke="#222" stroke-width="1.2" rx="2" /><text x="298" y="188.5" text-anchor="middle" fill="#fff" font-weight="600" >U2</text><rect x="270.5" y="157.5" width="55" height="55" fill="none" stroke="#1f6fd0" stroke-width="2.2" rx="3" /><circle cx="319" cy="171" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><circle cx="319" cy="185" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><circle cx="319" cy="199" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><circle cx="277" cy="174.5" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><circle cx="277" cy="188.5" r="3.15" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><path d="M319 185L376.435 229.45" stroke="#1f6fd0" stroke-width="2" fill="none" stroke-dasharray="6 4"/><rect x="343.5" y="160.5" width="21" height="21" fill="url(#h)" stroke="#c62828" stroke-width="1.6" /><rect x="375" y="158.5" width="176" height="24" fill="#fff" stroke="#c62828" stroke-width="1.6" rx="12" /><text x="385" y="175" text-anchor="start" fill="#c62828" >⚠ Move U2 back  ·  more ▾</text><circle cx="567" cy="170.5" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="567" y="175.2" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">11</text><circle cx="438.7" cy="367" r="4.025" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><circle cx="465.3" cy="367" r="4.025" fill="#c4782f" stroke="#6b4a20" stroke-width="0.8" /><path d="M438.7 367.0Q452.0 395.0 465.3 367.0" fill="none" stroke="#1f6fd0" stroke-width="3" stroke-dasharray="6 3"/><rect x="411.02" y="338.1" width="81.96" height="19.2" fill="#fff" stroke="#1f6fd0" stroke-width="1.2" rx="3" /><text x="452" y="351.9" text-anchor="middle" fill="#1f6fd0" font-size="12" >J1 · 0.3 in</text><rect x="613" y="294.9" width="59.5" height="16.1" fill="none" stroke="#b26a00" stroke-width="2.4" rx="8" /><path d="M641 311L641 454.5" stroke="#b26a00" stroke-width="1.3" fill="none" /><rect x="487" y="454.5" width="286" height="52" fill="#fff8e6" stroke="#b26a00" stroke-width="1.4" rx="4" /><text x="497" y="473.5" text-anchor="start" fill="#8a5200" >⚠ 0.28 mm gap, the bit needs 0.40 mm</text><rect x="497" y="480.5" width="128" height="20" fill="#f3f3f3" stroke="#8a8f95" stroke-width="1.1" rx="3" /><text x="561" y="494.5" text-anchor="middle" fill="#222" >Choose a finer bit</text><circle cx="791" cy="480.5" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="791" y="485.2" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">18</text><path d="M130 153.5L130 73" stroke="#7c3aed" stroke-width="1.2" fill="none" stroke-dasharray="4 3"/><rect x="82" y="51" width="96" height="22" fill="#fff" stroke="#7c3aed" stroke-width="1.4" rx="11" /><text x="130" y="66" text-anchor="middle" fill="#7c3aed" >Case → Part</text><circle cx="196" cy="62" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="196" y="66.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">13</text><rect x="605.12" y="75.6" width="113.76" height="19.2" fill="#f7f8fa" stroke="none" stroke-width="1.2" rx="3" /><text x="662" y="89.4" text-anchor="middle" fill="#7c3aed" font-size="12" >REF case outline</text><circle cx="736" cy="87" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="736" y="91.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">12</text><rect x="473.445" y="125.55" width="111.11" height="17.6" fill="#bfe3cb" stroke="none" stroke-width="1.2" rx="3" /><text x="529" y="138.2" text-anchor="middle" fill="#7c3aed" font-size="11" >REF screen window</text><circle cx="319" cy="232.25" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="319" y="236.95" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">9</text><path d="M67 528L837 528" stroke="#444" stroke-width="1" fill="none" /><path d="M67 523L67 533" stroke="#444" stroke-width="1" fill="none" /><path d="M837 523L837 533" stroke="#444" stroke-width="1" fill="none" /><rect x="426.92" y="516.6" width="50.16" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="452" y="530.4" text-anchor="middle" fill="#222" font-size="12" >220 mm</text><path d="M67 423L67 535" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><path d="M837 423L837 535" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><path d="M24 108L24 416" stroke="#444" stroke-width="1" fill="none" /><path d="M19 108L29 108" stroke="#444" stroke-width="1" fill="none" /><path d="M19 416L29 416" stroke="#444" stroke-width="1" fill="none" /><rect x="11.64" y="250.6" width="24.72" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="24" y="264.4" text-anchor="middle" fill="#222" font-size="12" >88</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,116 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-02", device: .wide)
+
+AppWindow(type: "Electronics", units: "mm · 0.01", selected: "U2, J1 and net SCL selected", hint: "Clear 1 overlap first.") tools: {
+  ToolSets()
+  Separator()
+  ToolButton("Board"); ToolButton("Place part"); ToolButton("Route")
+  HBoxLayout(spacing: 0) { ToolButton("Make jumper"); ToolButton("Make trace") }.id("E14"); Callout(14)
+  ToolButton("Auto layout ▾").id("E10"); Callout(10)
+  ToolButton("Place from case"); ToolButton("Design check"); ToolButton("Build sheet")
+  ToolButton("Board to 3D").id("E16"); Callout(16)
+  ToolButton("Mill this board").disabled().id("E17"); Callout(17)
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Netlist")
+    TreeWidgetItem("Controller board", expanded: true) {
+      ProcessChip(process: "CNC")
+      TreeWidgetItem("Controls (10)")
+      TreeWidgetItem("Thumbstick")
+      TreeWidgetItem("U2 ADC").selected()
+      TreeWidgetItem("Pi Zero 2 W") { ProcessChip(process: "bought") }
+      TreeWidgetItem("USB-C charger")
+      TreeWidgetItem("microSD socket")
+      TreeWidgetItem("Power switch")
+      TreeWidgetItem("J1 jumper")
+      TreeWidgetItem("Connections 63 / 64", hasChildren: true) { Callout(19) }.id("E19")
+    }
+    TreeWidgetItem("Front shell") { ProcessChip(process: "print") }
+    TreeWidgetItem("Back shell") { ProcessChip(process: "print") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Controls"); ListWidgetItem("Power") }
+} viewport: {
+  VBoxLayout(spacing: 0) {
+    ViewStrip {
+      ViewSwitcher(view: "Board").id("E1"); Callout(1)
+      Spacer()
+      HBoxLayout(spacing: 10) {
+        CheckBox("Top copper", checked: true); CheckBox("Bottom copper", checked: true); CheckBox("Silkscreen", checked: true); CheckBox("Drill", checked: true)
+      }
+      .id("E4")
+      Callout(4)
+    }
+    ZStack {
+      ZStack { ZStack { ZStack { BoardPicture(picture: "SCR-ELEC-02/board.svg", height: 592).id("E9") }.id("E11") }.id("E12") }.id("E13")
+    }
+    .id("E18")
+    HBoxLayout(spacing: 8) {
+      Text("ⓘ"); Label("This board has 64 connections. KiCad is a better tool for it.")
+      PushButton("Link a KiCad file"); PushButton("Not now"); Callout(20)
+      Spacer()
+    }
+    .padding(.horizontal, 8).frame(height: 56).id("E20")
+  }
+  .frame(width: 904, height: 682)
+} right: {
+  VBoxLayout(spacing: 4) {
+    Label("Board").bold()
+    HBoxLayout(spacing: 4) {
+      VBoxLayout(spacing: 4) {
+        HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("220 mm"); Label("Height:"); LineEdit("88 mm") }
+        HBoxLayout(spacing: 4) { Label("Corner radius:").frame(width: 84); LineEdit("22 mm") }
+      }
+      .id("E2")
+      Callout(2)
+    }
+    HBoxLayout(spacing: 4) { Label("Layers:"); ComboBox(items: ["1 (single-sided)", "2 (double-sided)"], currentText: "2 (double-sided)").id("E3"); Callout(3) }
+    Separator()
+    HBoxLayout { Label("U2 ADC").bold(); Callout(5) }
+    GridLayout(columns: 2, spacing: 4) {
+      HBoxLayout(spacing: 4) { Label("X:"); LineEdit("−44 mm") }
+      HBoxLayout(spacing: 4) { Label("Y:"); LineEdit("22 mm") }
+      HBoxLayout(spacing: 4) { Label("Rotation:"); LineEdit("0°") }
+      HBoxLayout(spacing: 4) { Label("Side:"); ComboBox(items: ["Top", "Bottom"], currentText: "Top") }
+    }
+    .id("E5")
+    Separator()
+    HBoxLayout { Label("Rules").bold(); Callout(6) }
+    VBoxLayout(spacing: 3) {
+      Label("Width 0.6 mm  ·  Clearance 0.4 mm")
+      Text("From the 30° V-bit at 0.1 mm").foregroundStyle(.secondary)
+    }
+    .id("E6")
+    Separator()
+    HBoxLayout { Label("Route · SCL").bold(); Callout(7) }
+    VBoxLayout(spacing: 4) {
+      Label("U2 SCL to Pi GPIO 3")
+      HBoxLayout(spacing: 4) { PushButton("Assist"); PushButton("Lock trace"); PushButton("Via") }
+      HBoxLayout(spacing: 4) { Label("Width:"); LineEdit("0.6 mm") }
+    }
+    .id("E7")
+    Separator()
+    HBoxLayout { Label("J1 jumper").bold(); Callout(15) }
+    VBoxLayout(spacing: 4) {
+      HBoxLayout(spacing: 4) { Label("Length:"); LineEdit("0.3 in"); Label("Pad:"); LineEdit("2.0 mm") }
+      HBoxLayout(spacing: 4) { Label("Drill:"); LineEdit("0.9 mm"); PushButton("Use 0 Ω resistor") }
+    }
+    .id("E15")
+    Separator()
+    HBoxLayout { Label("Design check").bold(); Callout(8) }
+    VBoxLayout(spacing: 4) {
+      Text("⚠ 1 error · 1 unrouted").foregroundStyle(.red).bold()
+      ListWidget { ListWidgetItem("SDA and 5V overlap"); ListWidgetItem("SCL is not routed") }
+    }
+    .id("E8")
+    Spacer()
+  }
+  .padding(.horizontal, 6)
+} history: {
+  Step(label: "Board outline"); Step(label: "Controls"); Step(label: "Pi and power"); Step(label: "Pin map"); Step(label: "Traces"); Step(label: "J1"); Step(label: "Move U2", state: "active")
+  RollbackBar()
+}
```
