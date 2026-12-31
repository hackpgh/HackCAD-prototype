---
id: SCR-ELEC-03.CR-2
target: SCR-ELEC-03
kind: correction
version: pending
date: 2026-12-30
issue: "#128"
summary: "The view switcher, Split and the first schematic as built: a click on a view shows it alone with the board of its kind opened last, Split puts a second view beside it, extra copper is marked, and the schematic is read-only with dots only at joins (#128)"
pins: [definition@0.12.4]
from: a8a1b520bfcb
to: 7cb08b433b18
---

## Clauses

@ E2 edit
~ Symbols | one per part in the netlist | ANSI [-symbols by default,-]{+symbols,+} with designator and [-value;-]{+value and the names of the pins that need one;+} IEC{+ symbols+} when the project asks for it{+ are not built yet (#133)+}
@ E3 edit
~ Nets | the netlist | lines with a dot where three or more [-connections-]{+ends+} [-meet;-]{+meet, and none where lines only cross; a supply, a ground and a+} long [-runs-]{+run+} [-are-]{+have+} [-replaced-]{+the+} [-by-]{+name of the+} net [-labels; power is -]at [-the-]{+every+} [-top-]{+pin+} [-and-]{+instead+} [-ground-]{+of+} [-at the bottom-]{+lines+}
@ E4 edit
~ Symbol style | "ANSI", "IEC" | in the view's menu; kept with the [-project-]{+project. Not built yet (#133)+}
@ E5 edit
~ Tidy layout | — | lays out every symbol again after "This moves symbols you placed." is [-confirmed-]{+confirmed. Not built yet (#133)+}
@ S3 edit
~ state selected: the part or net is highlighted here, in the other views and in the [-tree-]{+tree, and the panel Circuit lists each pin with its net and the holes of the part+}
@ S4 insert after S3
+ state too large: the circuit has more pins than can be drawn → a sentence says so in place of the drawing
@ I1 edit
~ entry: Schematic in the switcher, or Netlist in the [-tree-]{+tree, by a double-click, Enter or "Open schematic" in its menu+}
@ I2 edit
~ drag a symbol to tidy the drawing; its lines follow; undo [-works-]{+works. Not built yet (#133); dragging moves the paper, and the wheel zooms+}
@ I3 edit
~ clicking a symbol or net selects it in every [-view;-]{+view, and Esc selects nothing;+} Split shows the schematic beside the board or breadboard
@ A1 edit
~ Tab steps through symbols in reading order and announces designator, value and [-nets-]{+nets; Shift+Tab goes back, and after the last symbol the focus leaves the drawing+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Drag a symbol to tidy the drawing") tools: {
+AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Click a part or a line to light it up in every view. Drag the paper to move it, turn the wheel to zoom") tools: {
   ToolSets()
@@ -30,3 +30,5 @@
       ViewSwitcher(view: "Schematic").id("E1"); Callout(1)
+      ToolButton("Split ▾")
       Spacer()
+      PushButton("Back to 3D")
       Label("Symbol style:"); ComboBox(items: ["ANSI", "IEC"], currentText: "ANSI").frame(width: 80).id("E4"); Callout(4)
@@ -44,9 +46,7 @@
 } right: {
+  Label("Circuit")
   Label("R1 · 220 Ω").bold()
-  FormLayout {
-    FormRow("Net A:") { Label("D9") }
-    FormRow("Net B:") { Label("LED anode") }
-    FormRow("Breadboard:") { Label("b18 – b22") }
-  }
-  .padding(6)
+  Label("Pin 1: net D9")
+  Label("Pin 2: net LED_A")
+  Label("Breadboard: b18, b22")
   Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist and is read-only in version 1; symbols can be moved to tidy it.
+The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist each time the circuit changes and is read-only in version 1. Moving symbols to tidy it comes with the better layout.
+
+The picture above shows Symbol style and Tidy layout, which are not built yet. A supply and a ground are never drawn as long lines: every pin on them has its own mark with the name of the net, so that no line has to cross the page for them.
--- a/schematic.svg
+++ b/schematic.svg
@@ -1 +1,88 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 604" width="904" height="604" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="604" fill="#f7f8fa"/><rect x="24" y="14" width="856" height="576" fill="#fff" stroke="#cfd4d9" stroke-width="1" /><rect x="150" y="150" width="160" height="300" fill="#f3f5f7" stroke="#222" stroke-width="1.8" /><text x="230" y="290" text-anchor="middle" fill="#222" font-size="15" font-weight="600" >U1</text><text x="230" y="310" text-anchor="middle" fill="#222" >Arduino Nano</text><text x="300" y="184" text-anchor="end" fill="#222" >5V</text><text x="300" y="234" text-anchor="end" fill="#222" >D9</text><text x="300" y="294" text-anchor="end" fill="#222" >D2</text><text x="300" y="354" text-anchor="end" fill="#222" >A0</text><text x="300" y="424" text-anchor="end" fill="#222" >GND</text><path d="M310 180L360 180L360 110" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M360 110L760 110" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="360" cy="110" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M560 110V78M548 78h24" fill="none" stroke="#222" stroke-width="2" /><text x="560" y="68" text-anchor="middle" fill="#c62828" font-weight="600" >5V</text><path d="M310 420L360 420L360 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M360 500L760 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="560" cy="110" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M560 500v24M544 524h32M550 531h20M556 538h8" fill="none" stroke="#222" stroke-width="2" /><text x="590" y="534" text-anchor="start" fill="#222" font-weight="600" >GND</text><path d="M310 230L372 230" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="368" y="214" width="74" height="32" fill="#1f6fd0" stroke="#1f6fd0" stroke-width="1.8" rx="4" fill-opacity=".12"/><path transform="translate(372 230) rotate(0)" d="M0 0h10l5-9 9 18 9-18 9 18 9-18 5 9h10" fill="none" stroke="#1f6fd0" stroke-width="2"/><text x="405" y="206" text-anchor="middle" fill="#1f6fd0" font-weight="600" >R1 220 Ω</text><path d="M438 230L480 230L480 262" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M466.0 262.0L494.0 262.0L480.0 286.0z" fill="#fff" stroke="#222" stroke-width="1.8" stroke-linejoin="round" /><path d="M466 287L494 287" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M480 287L480 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="480" cy="500" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M498 266.0l14 -10m-5 0h5v5" fill="none" stroke="#222" stroke-width="1.4" /><path d="M507 271.4l14 -10m-5 0h5v5" fill="none" stroke="#222" stroke-width="1.4" /><text x="520" y="284" text-anchor="start" fill="#222" >D1 red</text><path d="M310 290L400 290" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="400" y="279" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="422" y="294" text-anchor="middle" fill="#222" >D2</text><rect x="578" y="279" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="600" y="294" text-anchor="middle" fill="#222" >D2</text><path d="M600 301L600 352" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M600 392L600 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="600" cy="500" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><circle cx="600" cy="355" r="3.4" fill="#fff" stroke="#222" stroke-width="1.6" /><circle cx="600" cy="389" r="3.4" fill="#fff" stroke="#222" stroke-width="1.6" /><path d="M612 354L612 390" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M612 372L622 372" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><text x="632" y="376" text-anchor="start" fill="#222" >S1</text><path d="M760 110L760 190" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="760" cy="222" r="27" fill="#fff" stroke="#222" stroke-width="1.5" /><path transform="translate(760 189) rotate(90)" d="M0 0h10l5-9 9 18 9-18 9 18 9-18 5 9h10" fill="none" stroke="#222" stroke-width="2"/><path d="M716 196l16 10m-6 0h6v-6" fill="none" stroke="#222" stroke-width="1.4" /><path d="M716 206l16 10m-6 0h6v-6" fill="none" stroke="#222" stroke-width="1.4" /><text x="796" y="226" text-anchor="start" fill="#222" >LDR1</text><path d="M760 255L760 350" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><circle cx="760" cy="350" r="3.6" fill="#222" stroke="#222" stroke-width="1.3" /><path d="M760 350L760 390" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path transform="translate(760 390) rotate(90)" d="M0 0h10l5-9 9 18 9-18 9 18 9-18 5 9h10" fill="none" stroke="#222" stroke-width="2"/><text x="776" y="427" text-anchor="start" fill="#222" >R2 10 kΩ</text><path d="M760 456L760 500" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M310 350L400 350" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="400" y="339" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="422" y="354" text-anchor="middle" fill="#222" >A0</text><path d="M760 350L716 350" fill="none" stroke="#222" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><rect x="672" y="339" width="44" height="22" fill="#fff" stroke="#222" stroke-width="1.3" rx="3" /><text x="694" y="354" text-anchor="middle" fill="#222" >A0</text><circle cx="126" cy="300" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="126" y="304.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">2</text><circle cx="660" cy="92" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="660" y="96.7" text-anchor="middle" fill="#fff" font-size="13" font-weight="700">3</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 604" width="904" height="604"><rect width="904" height="604" fill="#fff"/><g transform="translate(230 222) scale(1.5)"><rect x="160" y="-10" width="160" height="40" rx="4" fill="#dbeafe" stroke="#1f6fd0"/>
+<polyline points="-30,-10 30,-10 30,50 -30,50 -30,-10" fill="none" stroke="#222" />
+<polyline points="-60,0 -30,0" fill="none" stroke="#222" />
+<polyline points="-60,20 -30,20" fill="none" stroke="#222" />
+<polyline points="-60,40 -30,40" fill="none" stroke="#222" />
+<polyline points="60,0 30,0" fill="none" stroke="#222" />
+<polyline points="60,20 30,20" fill="none" stroke="#222" />
+<polyline points="60,40 30,40" fill="none" stroke="#222" />
+<text x="-26" y="4" font-family="Helvetica" font-size="10.2" textLength="12" fill="#222">5V</text>
+<text x="-26" y="24" font-family="Helvetica" font-size="10.2" textLength="18" fill="#222">GND</text>
+<text x="-59" y="17" font-family="Helvetica" font-size="7.6499999999999995" textLength="20" fill="#222">GND1</text>
+<text x="-26" y="44" font-family="Helvetica" font-size="10.2" textLength="18" fill="#222">GND</text>
+<text x="-59" y="37" font-family="Helvetica" font-size="7.6499999999999995" textLength="20" fill="#222">GND2</text>
+<text x="14" y="4" font-family="Helvetica" font-size="10.2" textLength="12" fill="#222">D2</text>
+<text x="14" y="24" font-family="Helvetica" font-size="10.2" textLength="12" fill="#222">D9</text>
+<text x="14" y="44" font-family="Helvetica" font-size="10.2" textLength="12" fill="#222">A0</text>
+<text x="-45" y="-16" font-family="Helvetica" font-size="10.2" textLength="90" fill="#222">U1 Arduino Nano</text>
+<polyline points="222,20 225,14 231,26 237,14 243,26 249,14 255,26 258,20" fill="none" stroke="#222" />
+<polyline points="210,20 222,20" fill="none" stroke="#222" />
+<polyline points="258,20 270,20" fill="none" stroke="#222" />
+<text x="216" y="4" font-family="Helvetica" font-size="10.2" textLength="48" fill="#222">R1 220 Ω</text>
+<polyline points="120,152 126,155 114,161 126,167 114,173 126,179 114,185 120,188" fill="none" stroke="#222" />
+<polyline points="120,140 120,152" fill="none" stroke="#222" />
+<polyline points="120,188 120,200" fill="none" stroke="#222" />
+<text x="132" y="174" font-family="Helvetica" font-size="10.2" textLength="48" fill="#222">R2 10 kΩ</text>
+<circle cx="330" cy="150" r="14" fill="none" stroke="#222"/>
+<polyline points="330,136 330,144" fill="none" stroke="#222" />
+<polyline points="337,144 323,144 330,156" fill="#222" stroke="#222" />
+<polyline points="337,156 323,156" fill="none" stroke="#222" />
+<polyline points="330,156 330,164" fill="none" stroke="#222" />
+<polyline points="345,158 353,166" fill="none" stroke="#222" />
+<polyline points="357,170 350,167 354,163" fill="#222" stroke="#222" />
+<polyline points="345,167 353,175" fill="none" stroke="#222" />
+<polyline points="357,179 350,176 354,172" fill="#222" stroke="#222" />
+<polyline points="330,120 330,136" fill="none" stroke="#222" />
+<polyline points="330,164 330,180" fill="none" stroke="#222" />
+<text x="363" y="161" font-family="Helvetica" font-size="10.2" textLength="36" fill="#222">D1 red</text>
+<circle cx="198" cy="-90" r="3" fill="none" stroke="#222"/>
+<circle cx="222" cy="-90" r="3" fill="none" stroke="#222"/>
+<polyline points="195,-98 225,-98" fill="none" stroke="#222" />
+<polyline points="210,-98 210,-108" fill="none" stroke="#222" />
+<polyline points="180,-90 195,-90" fill="none" stroke="#222" />
+<polyline points="225,-90 240,-90" fill="none" stroke="#222" />
+<text x="189" y="-114" font-family="Helvetica" font-size="10.2" textLength="42" fill="#222">S1 6 mm</text>
+<polyline points="-30,188 -36,185 -24,179 -36,173 -24,167 -36,161 -24,155 -30,152" fill="none" stroke="#222" />
+<polyline points="-52,188 -44,180" fill="none" stroke="#222" />
+<polyline points="-40,176 -43,183 -47,179" fill="#222" stroke="#222" />
+<polyline points="-52,179 -44,171" fill="none" stroke="#222" />
+<polyline points="-40,167 -43,174 -47,170" fill="#222" stroke="#222" />
+<polyline points="-30,200 -30,188" fill="none" stroke="#222" />
+<polyline points="-30,152 -30,140" fill="none" stroke="#222" />
+<text x="-18" y="174" font-family="Helvetica" font-size="10.2" textLength="66" fill="#222">LDR1 GL5528</text>
+<polyline points="-60,0 -66,-7 -84,-7 -84,7 -66,7 -60,0" fill="none" stroke="#222" />
+<text x="-80" y="4" font-family="Helvetica" font-size="10.2" textLength="12" fill="#06c">5V</text>
+<polyline points="-30,200 -30,210" fill="none" stroke="#222" />
+<polyline points="-39,210 -21,210 -21,226 -39,226 -39,210" fill="none" stroke="#222" />
+<text x="-36" y="222" font-family="Helvetica" font-size="10.2" textLength="12" fill="#06c">5V</text>
+<polyline points="120,-90 180,-90" fill="none" stroke="#222" />
+<polyline points="60,0 120,0" fill="none" stroke="#222" />
+<polyline points="120,-90 120,0" fill="none" stroke="#222" />
+<text x="64" y="-3" font-family="Helvetica" font-size="10.2" textLength="12" fill="#06c">D2</text>
+<polyline points="60,20 210,20" fill="none" stroke="#222" />
+<text x="64" y="17" font-family="Helvetica" font-size="10.2" textLength="12" fill="#06c">D9</text>
+<polyline points="270,20 330,20" fill="none" stroke="#222" />
+<polyline points="330,20 330,120" fill="none" stroke="#222" />
+<text x="274" y="17" font-family="Helvetica" font-size="10.2" textLength="30" fill="#06c">LED_A</text>
+<polyline points="60,40 120,40" fill="none" stroke="#222" />
+<polyline points="-30,90 120,90" fill="none" stroke="#222" />
+<polyline points="120,40 120,140" fill="none" stroke="#222" />
+<polyline points="-30,90 -30,140" fill="none" stroke="#222" />
+<circle cx="120" cy="90" r="3.6"/>
+<text x="64" y="37" font-family="Helvetica" font-size="10.2" textLength="12" fill="#06c">A0</text>
+<polyline points="-60,20 -66,13 -90,13 -90,27 -66,27 -60,20" fill="none" stroke="#222" />
+<text x="-86" y="24" font-family="Helvetica" font-size="10.2" textLength="18" fill="#06c">GND</text>
+<polyline points="-60,40 -66,33 -90,33 -90,47 -66,47 -60,40" fill="none" stroke="#222" />
+<text x="-86" y="44" font-family="Helvetica" font-size="10.2" textLength="18" fill="#06c">GND</text>
+<polyline points="330,180 330,190" fill="none" stroke="#222" />
+<polyline points="321,190 339,190" fill="none" stroke="#222" />
+<polyline points="324,194 336,194" fill="none" stroke="#222" />
+<polyline points="327,198 333,198" fill="none" stroke="#222" />
+<text x="321" y="212" font-family="Helvetica" font-size="10.2" textLength="18" fill="#06c">GND</text>
+<polyline points="240,-90 246,-97 270,-97 270,-83 246,-83 240,-90" fill="none" stroke="#222" />
+<text x="248" y="-86" font-family="Helvetica" font-size="10.2" textLength="18" fill="#06c">GND</text>
+<polyline points="120,200 120,210" fill="none" stroke="#222" />
+<polyline points="111,210 129,210" fill="none" stroke="#222" />
+<polyline points="114,214 126,214" fill="none" stroke="#222" />
+<polyline points="117,218 123,218" fill="none" stroke="#222" />
+<text x="111" y="232" font-family="Helvetica" font-size="10.2" textLength="18" fill="#06c">GND</text></g></svg>
```
