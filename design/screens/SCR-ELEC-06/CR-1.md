---
id: SCR-ELEC-06.CR-1
target: SCR-ELEC-06
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 7961a2d02ba5
to: 9a200d72dcb0
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,69 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "camera-slider — HackCAD", id: "SCR-ELEC-06", device: .wide)
+
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "7 connections", hint: "Click a pin, then where it goes.") tools: {
+  HBoxLayout(spacing: 0) { ToolButton("Model"); ToolButton("Motion"); ToolButton("Electronics", checked: true) }
+  Separator()
+  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring", checked: true); ToolButton("Cable chain"); ToolButton("Enclosure"); ToolButton("Pin map"); ToolButton("Design check")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Rail") { ProcessChip(process: "CNC") }
+    TreeWidgetItem("End plates (2)") { ProcessChip(process: "print") }
+    TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
+    TreeWidgetItem("Motors (2)") { ProcessChip(process: "bought") }
+    TreeWidgetItem("ESP32 DevKit") { ProcessChip(process: "bought") }
+    TreeWidgetItem("TMC2209 × 2") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Buck 12 V to 5 V") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Limit switch") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Cable chain") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Mounting plate") { ProcessChip(process: "print") }
+    TreeWidgetItem("Wiring (7)").selected()
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Motion"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
+} viewport: {
+  VBoxLayout(spacing: 6) {
+    BoardPicture(picture: "SCR-ELEC-06/slider.svg", height: 340).id("E4")
+    VBoxLayout(spacing: 6) {
+      HBoxLayout(spacing: 8) {
+        Callout(1); Label("Wiring").bold(); Spacer()
+        Label("7 connections · 2.9 m with spare").bold().id("E5"); Callout(5)
+      }
+      TableView(columns: ["From", "To", "Net", "Length", "With spare", "Cable path"], rows: [
+        ["Slide motor", "Driver 1 OUT", "SLIDE", "0.45 m", "0.50 m", "Free cable"],
+        ["Pan motor", "Driver 2 OUT", "PAN", "0.95 m · typed", "1.05 m", "Cable chain"],
+        ["Limit switch", "ESP32 GPIO 34", "HOME", "0.75 m", "0.83 m", "Free cable"],
+        ["12 V jack", "Buck IN", "12V", "0.12 m", "0.13 m", "Free cable"],
+        ["Buck OUT", "ESP32 5V", "5V", "0.10 m", "0.11 m", "Free cable"],
+        ["Driver 1 STEP", "ESP32 GPIO 26", "SLIDE_STEP", "0.13 m", "0.14 m", "Free cable"],
+        ["Driver 2 STEP", "ESP32 GPIO 27", "PAN_STEP", "0.13 m", "0.14 m", "Free cable"]
+      ], selection: [1]).id("E1")
+    }
+    .padding(.horizontal, 8)
+    Spacer()
+  }
+  .frame(width: 904, height: 682)
+} right: {
+  VBoxLayout(spacing: 9) {
+    Label("Wiring").bold()
+    HBoxLayout(spacing: 6) { Label("Preset:"); ComboBox(items: ["2-axis stepper controller", "Emulator controls"], currentText: "2-axis stepper controller").id("E2"); Callout(2) }
+    HBoxLayout(spacing: 6) { PushButton("Paste pin list").id("E3"); Callout(3); Spacer() }
+    Separator()
+    Label("Pan motor to Driver 2").bold()
+    Text("The pan motor moves. How does its cable travel?")
+    HBoxLayout(spacing: 6) {
+      VBoxLayout(spacing: 7) { RadioButton("Free cable"); RadioButton("Cable chain", checked: true) }.id("E6")
+      Callout(6); Spacer()
+    }
+    HBoxLayout(spacing: 6) { Label("Length:"); LineEdit("0.95 m").frame(width: 110).id("E7"); Text("typed").italic().frame(width: 40); Callout(7); Spacer() }
+    Spacer()
+  }
+  .padding(6)
+} history: {
+  Step(label: "Modules"); Step(label: "Mounting plate"); Step(label: "Wiring", state: "active")
+  RollbackBar()
+}
--- /dev/null
+++ b/slider.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 340" width="904" height="340" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="340" fill="#f7f8fa"/><rect x="120" y="120" width="640" height="26" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><path d="M120 128L760 128" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><path d="M120 138L760 138" stroke="#9aa1a8" stroke-width="0.8" fill="none" /><rect x="104" y="76" width="18" height="114" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" /><rect x="758" y="76" width="18" height="114" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" /><rect x="92" y="88" width="12" height="28" fill="#4a5058" stroke="#222" stroke-width="1.3" /><rect x="64" y="66" width="40" height="40" fill="#4a5058" stroke="#222" stroke-width="1.3" rx="3" /><text x="84" y="56" text-anchor="middle" fill="#222" >Slide motor</text><rect x="400" y="70" width="120" height="126" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.3" rx="4" /><circle cx="460" cy="133" r="34" fill="#e8ebee" stroke="#6b7278" stroke-width="1.3" /><rect x="438" y="200" width="44" height="40" fill="#4a5058" stroke="#222" stroke-width="1.3" rx="3" /><text x="496" y="224" text-anchor="start" fill="#222" >Pan motor</text><text x="508" y="62" text-anchor="end" fill="#222" >Carriage</text><rect x="734" y="100" width="22" height="16" fill="#333" stroke="#111" stroke-width="1.2" rx="2" /><path d="M734 100L722 92" stroke="#333" stroke-width="2" fill="none" /><text x="728" y="84" text-anchor="end" fill="#222" >Limit switch</text><rect x="24" y="212" width="172" height="112" fill="#eef1f4" stroke="#6b7278" stroke-width="1.4" rx="5" /><rect x="34" y="222" width="52" height="92" fill="#23282e" stroke="#111" stroke-width="1.1" rx="2" /><text x="60" y="272" text-anchor="middle" fill="#fff" font-size="11" >ESP32</text><rect x="112" y="222" width="74" height="24" fill="#6b4fb0" stroke="#222" stroke-width="1.1" rx="2" /><text x="149" y="238" text-anchor="middle" fill="#fff" font-size="11" >Driver 1</text><rect x="112" y="252" width="74" height="24" fill="#6b4fb0" stroke="#222" stroke-width="1.1" rx="2" /><text x="149" y="268" text-anchor="middle" fill="#fff" font-size="11" >Driver 2</text><rect x="112" y="282" width="74" height="24" fill="#2f8a4e" stroke="#222" stroke-width="1.1" rx="2" /><text x="149" y="298" text-anchor="middle" fill="#fff" font-size="11" >Buck</text><path d="M84 106L84 200L149 200L149 222" fill="none" stroke="#1a7f37" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round" /><path d="M186 264L236 264L236 284" fill="none" stroke="#1f6fd0" stroke-width="3.4" stroke-linejoin="round" stroke-linecap="round" /><rect x="236" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="248" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="260" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="272" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="284" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="296" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="308" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="320" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="332" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="344" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="356" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="368" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="380" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="392" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="404" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="416" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="428" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="440" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="452" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="464" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><rect x="476" y="278" width="11" height="14" fill="#4a5058" stroke="#222" stroke-width="0.8" rx="2" /><path d="M488 285c30 0 30 -32 0 -32h-20" fill="none" stroke="#4a5058" stroke-width="12" /><path d="M468 253L460 253L460 240" fill="none" stroke="#1f6fd0" stroke-width="3.4" stroke-linejoin="round" stroke-linecap="round" /><rect x="319.02" y="300.6" width="81.96" height="19.2" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="360" y="314.4" text-anchor="middle" fill="#222" font-size="12" >Cable chain</text><path d="M745 100L745 36L216 36L216 300L196 300L196 318L86 308" fill="none" stroke="#c98a00" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round" /><rect x="490.72" y="25.55" width="198.56" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="590" y="38.2" text-anchor="middle" fill="#222" font-size="11" >Limit switch to GPIO 34 · 0.75 m</text><path d="M86 234L112 234" fill="none" stroke="#555" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" /><path d="M86 268L112 264" fill="none" stroke="#555" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" /><path d="M112 294L86 290" fill="none" stroke="#c62828" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" /><path d="M112 300L104 300L104 330L14 330L14 306" fill="none" stroke="#c62828" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round" /><rect x="6" y="286" width="18" height="20" fill="#333" stroke="#111" stroke-width="1" rx="2" /><circle cx="290" cy="256" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="290" y="260.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">4</text></svg>
\ No newline at end of file
```
