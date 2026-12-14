---
id: SCR-ELEC-04.CR-1
target: SCR-ELEC-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: ea696408f343
to: b25918f96c05
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/linked.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 560" width="904" height="560" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="560" fill="#f7f8fa"/><rect x="45" y="127.2" width="814" height="325.6" fill="#d5d9dd" stroke="#6b7278" stroke-width="1.6" rx="81.4" /><circle cx="82" cy="164.2" r="6.66" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="82" cy="415.8" r="6.66" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="822" cy="164.2" r="6.66" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="822" cy="415.8" r="6.66" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><path d="M126.4 308.5L372.1 308.5L372.1 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M159.7 341.8L181.9 319.6L381.5 319.6L381.5 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M93.1 341.8L111.6 360.3L156 360.3L185.6 330.7L390.9 330.7L390.9 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M126.4 375.1L163.4 375.1L196.7 341.8L400.3 341.8L400.3 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M777.6 219.7L733.2 219.7L711 241.9L711 308.5L531.9 308.5L531.9 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M744.3 253L722.1 275.2L722.1 319.6L522.5 319.6L522.5 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M810.9 253L792.4 271.5L755.4 271.5L733.2 293.7L733.2 330.7L513.1 330.7L513.1 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M777.6 286.3L744.3 319.6L744.3 341.8L503.7 341.8L503.7 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M792.4 401L792.4 386.2L759.1 352.9L494.3 352.9L494.3 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M733.2 401L696.2 364L484.9 364L484.9 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M452 423.2L452 382.5L447.3 375.1L447.3 265.2" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M137.5 386.2L170.8 401L437.9 401" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M466.1 401L681.4 401L696.2 415.8L718.4 415.8" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M437.9 401L466.1 401" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M133.8 197.5L267 197.5" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M133.8 212.3L267 212.3" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M311.4 193.8L355.8 193.8L381.5 219.7L381.5 255.6" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><path d="M311.4 208.6L341 208.6L372.1 241.9L372.1 255.6" fill="none" stroke="#9aa1a8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round" /><rect x="331.75" y="223.4" width="240.5" height="111" fill="none" stroke="#80878e" stroke-width="1.2" stroke-dasharray="6 4"/><circle cx="362.719" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="362.719" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="372.117" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="372.117" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="381.515" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="381.515" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="390.913" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="390.913" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="400.311" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="400.311" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="409.709" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="409.709" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="419.107" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="419.107" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="428.505" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="428.505" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="437.903" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="437.903" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="447.301" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="447.301" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="456.699" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="456.699" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="466.097" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="466.097" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="475.495" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="475.495" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="484.893" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="484.893" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="494.291" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="494.291" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="503.689" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="503.689" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="513.087" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="513.087" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="522.485" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="522.485" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="531.883" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="531.883" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="541.281" cy="255.59" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><circle cx="541.281" cy="265.21" r="3.33" fill="#9aa1a8" stroke="#777" stroke-width="0.6" /><text x="470.5" y="244.12" text-anchor="middle" fill="#333" >Pi Zero 2 W (bottom side)</text><rect x="115.3" y="297.4" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="126.4" cy="308.5" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="82" y="330.7" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="93.1" cy="341.8" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="148.6" y="330.7" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="159.7" cy="341.8" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="115.3" y="364" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="126.4" cy="375.1" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="766.5" y="208.6" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="777.6" cy="219.7" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="733.2" y="241.9" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="744.3" cy="253" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="799.8" y="241.9" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="810.9" cy="253" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="766.5" y="275.2" width="22.2" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><circle cx="777.6" cy="286.3" r="6.29" fill="#c9ced4" stroke="#222" stroke-width="1" /><rect x="722.1" y="395.45" width="22.2" height="12.95" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><rect x="781.3" y="395.45" width="22.2" height="12.95" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><rect x="78.3" y="175.3" width="66.6" height="66.6" fill="#80878e" stroke="#222" stroke-width="1" rx="2" /><circle cx="111.6" cy="208.6" r="25.9" fill="#a9b0b7" stroke="#222" stroke-width="1.3" /><rect x="281.8" y="116.1" width="59.2" height="51.8" fill="#c9ced4" stroke="#6b7278" stroke-width="1.2" rx="2" /><text x="311.4" y="145.7" text-anchor="middle" fill="#222" font-size="11" >microSD</text><rect x="585.2" y="119.8" width="44.4" height="22.2" fill="#80878e" stroke="#222" stroke-width="1" rx="1" /><text x="640.7" y="149.4" text-anchor="start" fill="#222" font-size="11" >power</text><rect x="418.7" y="426.9" width="66.6" height="33.3" fill="#80878e" stroke="#222" stroke-width="1.2" rx="2" /><text x="452" y="447.62" text-anchor="middle" fill="#fff" font-size="11" >USB-C</text><rect x="52.4" y="93.2" width="122" height="24" fill="#fff" stroke="#7c3aed" stroke-width="1.4" rx="12" /><text x="113.4" y="110.2" text-anchor="middle" fill="#7c3aed" >Linked · KiCad</text><path d="M818.3 97.19999999999999h14v11h-14z" fill="#80878e" stroke="#555" stroke-width="1.3" /><path d="M821.3 97.19999999999999v-4a4 4 0 0 1 8 0v4" fill="none" stroke="#555" stroke-width="1.6" /><rect x="263.3" y="182.7" width="51.8" height="51.8" fill="#80878e" stroke="#222" stroke-width="1.2" rx="2" /><text x="289.2" y="212.3" text-anchor="middle" fill="#fff" font-weight="600" >U2</text><rect x="718.1" y="391.45" width="30.2" height="20.95" fill="none" stroke="#e8700c" stroke-width="2.4" rx="3" /><rect x="777.3" y="391.45" width="30.2" height="20.95" fill="none" stroke="#e8700c" stroke-width="2.4" rx="3" /><circle cx="674" cy="164.2" r="6.66" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><circle cx="674" cy="164.2" r="11" fill="none" stroke="#e8700c" stroke-width="2.4" /><rect x="638.85" y="181.75" width="70.3" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="674" y="194.4" text-anchor="middle" fill="#a94f00" font-size="11" >hole added</text><rect x="718.905" y="351.55" width="87.79" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="762.8" y="364.2" text-anchor="middle" fill="#a94f00" font-size="11" >2 parts moved</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,72 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "pocket-arcade — HackCAD", id: "SCR-ELEC-04", device: .fit, chrome: "none")
+
+WindowAndStates(title: "pocket-arcade — HackCAD") window: {
+AppWindow(type: "Electronics", units: "mm · 0.01", selected: "Controller board selected", hint: "This board comes from KiCad. Change it there, or click Make a copy.") tools: {
+  ToolSets()
+  Separator()
+  ToolButton("Board")
+  ToolButton("Place part").disabled(); ToolButton("Pin map").disabled(); ToolButton("Route").disabled(); ToolButton("Make jumper").disabled(); ToolButton("Auto layout ▾").disabled()
+  ToolButton("Enclosure"); ToolButton("Design check"); ToolButton("Board to 3D")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Controller board") { Chip2(text: "Linked · KiCad", color: .purple, width: 94) }.selected()
+    TreeWidgetItem("Enclosure base") { ProcessChip(process: "print") }
+    TreeWidgetItem("Enclosure lid") { ProcessChip(process: "print") }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Controls"); ListWidgetItem("Power") }
+} viewport: {
+  VBoxLayout(spacing: 0) {
+    HBoxLayout(spacing: 10) {
+      Text("ⓘ")
+      Label("Controller board reloaded from KiCad: 2 parts moved, 1 hole added.").bold()
+      Callout(2)
+      Spacer()
+      PushButton("Show changes", checked: true); PushButton("Dismiss")
+    }
+    .padding(.horizontal, 10).frame(height: 44).border(.blue).id("E2")
+    ViewStrip { ViewSwitcher(view: "Board"); Spacer() }
+    BoardPicture(picture: "SCR-ELEC-04/linked.svg", height: 560)
+    Spacer()
+  }
+  .frame(width: 904, height: 682)
+} right: {
+  VBoxLayout(spacing: 8) {
+    HBoxLayout { Label("Linked board").bold(); Spacer(); Chip2(text: "Linked · KiCad", color: .purple).id("E1"); Callout(1) }
+    Label("pocket-arcade.kicad_pcb")
+    HBoxLayout { PushButton("Make a copy").id("E4"); Callout(4); Spacer() }
+    Separator()
+    HBoxLayout { Label("Show changes").bold(); Callout(3) }
+    ListWidget {
+      ListWidgetItem("Moved · SW9 Start").selected(); ListWidgetItem("Moved · SW10 Select"); ListWidgetItem("Added · hole H5, 3.2 mm")
+    }
+    .id("E3")
+    Separator()
+    HBoxLayout { Label("Parts").bold(); Callout(6) }
+    TableView(columns: ["Part", "Height"], rows: [["U1 Pi Zero 2 W", "5.0 mm"], ["U2 ADC", "1.8 mm"], ["J1 USB-C", "3.2 mm"], ["J2 microSD", "1.9 mm"], ["SW1–4 D-pad", "4.3 mm"], ["SW5–8 A, B, X, Y", "4.3 mm"], ["SW9 Start", "4.3 mm"], ["SW10 Select", "4.3 mm"], ["SW11 Power", "4 mm estimated"], ["JS1 Thumbstick", "12 mm estimated"]], rowHeaders: false).id("E6")
+    Spacer()
+  }
+  .padding(.horizontal, 6)
+} history: {
+  Step(label: "Board (linked)"); Step(label: "Enclosure")
+  RollbackBar()
+}
+} states: {
+  OtherState(when: "The banner when the KiCad file cannot be found", width: 700) {
+    HBoxLayout(spacing: 10) {
+      Text("⚠").foregroundStyle(.orange)
+      Label("Can't find pocket-arcade.kicad_pcb. Showing the version from 7 Dec.").bold()
+      Spacer()
+      PushButton("Locate file").id("E5"); Callout(5)
+    }
+    .padding(8).border(.orange)
+  }
+  OtherState(when: "The panel with no change to report", width: 300) {
+    HBoxLayout { Text("✓ Up to date · saved 14:32").foregroundStyle(.green); Spacer() }
+  }
+}
```
