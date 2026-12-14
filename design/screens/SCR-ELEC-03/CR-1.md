---
id: SCR-ELEC-03.CR-1
target: SCR-ELEC-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 216a8774d6f3
to: a8a1b520bfcb
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,56 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "night-light — HackCAD", id: "SCR-ELEC-03", device: .wide)
+
+AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Drag a symbol to tidy the drawing") tools: {
+  ToolSets()
+  Separator()
+  ToolButton("Board"); ToolButton("Place part"); ToolButton("Wire"); ToolButton("Promote ▾"); ToolButton("Design check"); ToolButton("Build sheet")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Netlist")
+    TreeWidgetItem("Breadboard layout", expanded: true) {
+      TreeWidgetItem("Arduino Nano") { ProcessChip(process: "bought") }
+      TreeWidgetItem("R1 220 Ω") { ProcessChip(process: "bought", on: true) }.selected()
+      TreeWidgetItem("D1 LED") { ProcessChip(process: "bought") }
+      TreeWidgetItem("S1 button") { ProcessChip(process: "bought") }
+      TreeWidgetItem("LDR1") { ProcessChip(process: "bought") }
+      TreeWidgetItem("R2 10 kΩ") { ProcessChip(process: "bought") }
+      TreeWidgetItem("Wires × 9")
+    }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Parts"); ListWidgetItem("Proto") }
+} viewport: {
+  VBoxLayout(spacing: 0) {
+    ViewStrip {
+      ViewSwitcher(view: "Schematic").id("E1"); Callout(1)
+      Spacer()
+      Label("Symbol style:"); ComboBox(items: ["ANSI", "IEC"], currentText: "ANSI").frame(width: 80).id("E4"); Callout(4)
+      ToolButton("Tidy layout").border(.separator).id("E5"); Callout(5)
+      ToolButton("☰", checked: true)
+    }
+    ZStack { BoardPicture(picture: "SCR-ELEC-03/schematic.svg", height: 604, cube: false).id("E2") }.id("E3")
+    HBoxLayout(spacing: 8) {
+      Text("ⓘ"); Label("Read-only in this version. Change connections on the breadboard or board.").id("E6"); Callout(6)
+      Spacer()
+    }
+    .padding(.horizontal, 10).frame(height: 44)
+  }
+  .frame(width: 904, height: 682)
+} right: {
+  Label("R1 · 220 Ω").bold()
+  FormLayout {
+    FormRow("Net A:") { Label("D9") }
+    FormRow("Net B:") { Label("LED anode") }
+    FormRow("Breadboard:") { Label("b18 – b22") }
+  }
+  .padding(6)
+  Spacer()
+} history: {
+  Step(label: "Netlist"); Step(label: "Breadboard"); Step(label: "Wires")
+  RollbackBar()
+}
--- /dev/null
+++ b/schematic.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 604" width="904" height="604" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="604" fill="#f7f8fa"/><rect x="24" y="14" width="856" height="576" fill="#fff" stroke="#cfd4d9" stroke-width="1" /><rect x="150" y="150" width="160" height="300" fill="#f3f5f7" stroke="#222" stroke-width="1.8" /><text x="230" y="290" text-anchor="middle" fill="#222" font-size="15" font-weight="600" >U1</text><text x="230" y="310" text-anchor="middle" fill="#222" >Arduino Nano</text><text x="300" y="184" text-anchor="end" fill="#222" >5V</text><text x="300" y="234" text-anchor="end" fill="#222" >D9</text><text x="300" y="294" text-anchor="end" fill="#222" >D2</text><text x="300" y="354" text-anchor="end" fill="#222" >A0</text><text x="300" y="424" text-anchor="end" fill="#222" >GND</text><path d="M310 180L360 180L360 110" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M360 110L760 110" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="360" cy="110" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M560 110V78M548 78h24" fill="none" stroke="#222" stroke-width="2" /><text x="560" y="68" text-anchor="middle" fill="#c62828" font-weight="600" >5V</text><path d="M310 420L360 420L360 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M360 500L760 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="560" cy="110" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M560 500v24M544 524h32M550 531h20M556 538h8" fill="none" stroke="#222" stroke-width="2" /><text x="590" y="534" text-anchor="start" fill="#222" font-weight="600" >GND</text><path d="M310 230L372 230" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="368" y="214" width="74" height="32" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.8" rx="4" fill-opacity=".12"/><path transform="translate(372 230) rotate(0)" d="M0 0h10l5-9 9 18 9-18 9 18 9-18 5 9h10" fill="none" stroke="#1f6fd0" stroke-width="2"/><text x="405" y="206" text-anchor="middle" fill="#1f6fd0" font-weight="600" >R1 220 Ω</text><path d="M438 230L480 230L480 262" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M466.0 262.0L494.0 262.0L480.0 286.0z" fill="#fff" stroke="#222" stroke-width="1.8" stroke-linejoin="round" /><path d="M466 287L494 287" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M480 287L480 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="480" cy="500" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M498 266.0l14 -10m-5 0h5v5" fill="none" stroke="#222" stroke-width="1.4" /><path d="M507 271.4l14 -10m-5 0h5v5" fill="none" stroke="#222" stroke-width="1.4" /><text x="520" y="284" text-anchor="start" fill="#222" >D1 red</text><path d="M310 290L400 290" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="400" y="279" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="422" y="294" text-anchor="middle" fill="#222" >D2</text><rect x="578" y="279" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="600" y="294" text-anchor="middle" fill="#222" >D2</text><path d="M600 301L600 352" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M600 392L600 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="600" cy="500" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><circle cx="600" cy="355" r="3.4" fill="#fff" stroke="#222" stroke-width="1.6" /><circle cx="600" cy="389" r="3.4" fill="#fff" stroke="#222" stroke-width="1.6" /><path d="M612 354L612 390" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M612 372L622 372" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><text x="632" y="376" text-anchor="start" fill="#222" >S1</text><path d="M760 110L760 190" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="760" cy="222" r="27" fill="#fff" stroke="#222" stroke-width="1.5" /><path transform="translate(760 189) rotate(90)" d="M0 0h10l5-9 9 18 9-18 9 18 9-18 5 9h10" fill="none" stroke="#222" stroke-width="2"/><path d="M716 196l16 10m-6 0h6v-6" fill="none" stroke="#222" stroke-width="1.4" /><path d="M716 206l16 10m-6 0h6v-6" fill="none" stroke="#222" stroke-width="1.4" /><text x="796" y="226" text-anchor="start" fill="#222" >LDR1</text><path d="M760 255L760 350" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="760" cy="350" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M760 350L760 390" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path transform="translate(760 390) rotate(90)" d="M0 0h10l5-9 9 18 9-18 9 18 9-18 5 9h10" fill="none" stroke="#222" stroke-width="2"/><text x="776" y="427" text-anchor="start" fill="#222" >R2 10 kΩ</text><path d="M760 456L760 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M310 350L400 350" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="400" y="339" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="422" y="354" text-anchor="middle" fill="#222" >A0</text><path d="M760 350L716 350" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="672" y="339" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="694" y="354" text-anchor="middle" fill="#222" >A0</text><circle cx="126" cy="300" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="126" y="304.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">2</text><circle cx="660" cy="92" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="660" y="96.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">3</text></svg>
\ No newline at end of file
```
