---
id: SCR-ELEC-09.CR-1
target: SCR-ELEC-09
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: fc1a481e22af
to: 83aa3147cc76
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,82 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "mill-stand — HackCAD", id: "SCR-ELEC-09", device: .fit, chrome: "none")
+
+WindowAndStates(title: "mill-stand — HackCAD") window: {
+AppWindow(type: "Woodworking", units: "in · 1/32 · stock: 3/4 in birch plywood", selected: "Display cable selected", hint: "Click a finding to select the part and zoom to it") tools: {
+  ToolSets()
+  Separator()
+  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring"); ToolButton("Pin map"); ToolButton("Enclosure"); ToolButton("Design check", checked: true)
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut") }
+    TreeWidgetItem("Pod", expanded: true) {
+      ProcessChip(process: "cut")
+      TreeWidgetItem("Pod face") { ProcessChip(process: "laser") }
+      TreeWidgetItem("Controls (6)") { ProcessChip(process: "bought") }
+      TreeWidgetItem("ESP32 DevKit") { ProcessChip(process: "bought") }
+      TreeWidgetItem("Relay module") { ProcessChip(process: "bought") }
+      TreeWidgetItem("Display cable") { ProcessChip(process: "bought", on: true) }.selected()
+    }
+    TreeWidgetItem("Wiring (6)")
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Hardware"); ListWidgetItem("Electronics") }
+} viewport: {
+  BoardPicture(picture: "SCR-ELEC-09/pod.svg", height: 648, face: "shared/cube.svg").frame(height: 682)
+} right: {
+  VBoxLayout(spacing: 9) {
+    HBoxLayout { Label("Design check").bold(); Callout(1); Spacer() }
+    VBoxLayout(spacing: 9) {
+      HBoxLayout(spacing: 5) { Finding(level: "Error", line: "Display cable bends to 8 mm. It needs at least 12 mm.", selected: true).id("E4"); Callout(4) }
+      HBoxLayout(spacing: 5) { Finding(level: "OK", line: "The E-stop breaks the mill's power through the relay.").id("E2"); Callout(2) }
+      HBoxLayout(spacing: 5) {
+        VBoxLayout(spacing: 9) {
+          Finding(level: "OK", line: "3 mm clear around every part")
+          Finding(level: "OK", line: "USB port lines up with the side hole")
+        }
+        .id("E5")
+        Callout(5)
+      }
+    }
+    .id("E1")
+    Spacer()
+  }
+  .padding(6)
+} history: {
+  Step(label: "Controls"); Step(label: "Layout"); Step(label: "Labels"); Step(label: "Wiring")
+  RollbackBar()
+}
+} states: {
+  OtherState(when: "In a project with a battery (pocket-arcade)", width: 330) {
+    HBoxLayout(spacing: 8) {
+      VBoxLayout(spacing: 8) {
+        Finding(level: "Warning", line: "Battery: 2 of 3 points to confirm")
+        CheckBox("Protected cell", checked: true); CheckBox("Fuse fitted"); CheckBox("No sharp edges near the pocket")
+      }
+      .id("E3")
+      Callout(3)
+    }
+  }
+  OtherState(when: "In a project with a moving cable (camera-slider)", width: 330) {
+    HBoxLayout(spacing: 8) {
+      VBoxLayout(spacing: 6) {
+        Label("Cable chain").bold()
+        FormLayout {
+          FormRow("Length:") { Label("338 mm") }
+          FormRow("Links:") { Label("23") }
+          FormRow("Bend radius:") { Label("28 mm") }
+          FormRow("Travel covered:") { Label("500 mm") }
+        }
+      }
+      .id("E6")
+      Callout(6)
+    }
+  }
+  OtherState(when: "If the E-stop were wired to a pin only", width: 330) {
+    Finding(level: "Error", line: "The E-stop only tells the ESP32. It must cut motor power itself, or through a relay.")
+  }
+}
--- /dev/null
+++ b/pod.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 648" width="904" height="648" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="904" height="648" fill="#f7f8fa"/><rect x="162" y="60" width="590" height="500" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.6" /><rect x="182" y="80" width="550" height="460" fill="#eceae4" stroke="#6b7278" stroke-width="1.2" /><text x="192" y="585" text-anchor="start" fill="#222" >Pod, seen from the back</text><rect x="330" y="110" width="200" height="130" fill="#2f6f4f" stroke="#1d4a34" stroke-width="1.3" rx="3" /><rect x="350" y="124" width="160" height="90" fill="#12181f" stroke="#111" stroke-width="1.3" /><text x="430" y="174" text-anchor="middle" fill="#fff" >2.4 in display</text><circle cx="262" cy="400" r="42" fill="#c9ced4" stroke="#6b7278" stroke-width="1.3" /><circle cx="262" cy="400" r="26" fill="#b3261e" stroke="#6d1611" stroke-width="1.3" /><text x="262" y="462" text-anchor="middle" fill="#222" >E-stop</text><rect x="226" y="250" width="86" height="70" fill="#2b4c9b" stroke="#1c2f63" stroke-width="1.3" rx="3" /><rect x="240" y="262" width="44" height="44" fill="#3b6fd8" stroke="#1c2f63" stroke-width="1.3" /><text x="220" y="240" text-anchor="start" fill="#222" >Relay module</text><rect x="560" y="250" width="74" height="150" fill="#23282e" stroke="#111" stroke-width="1.3" rx="3" /><rect x="578" y="262" width="38" height="42" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><text x="597" y="350" text-anchor="middle" fill="#fff" >ESP32</text><rect x="584" y="392" width="26" height="16" fill="#d4d9de" stroke="#6b7278" stroke-width="1.3" /><rect x="542" y="232" width="110" height="186" fill="none" stroke="#2e7d32" stroke-width="1.5" rx="2" stroke-dasharray="6 4"/><rect x="650" y="319.55" width="84" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="692" y="332.2" text-anchor="middle" fill="#2e7d32" font-size="11" >✓ 3 mm clear</text><path d="M597 408L597 540" stroke="#2e7d32" stroke-width="1.4" fill="none" stroke-dasharray="5 4"/><rect x="580" y="538" width="34" height="24" fill="#fff" stroke="#6b7278" stroke-width="1.3" /><rect x="621.935" y="489.55" width="76.13" height="17.6" fill="#fff" stroke="none" stroke-width="1.2" rx="3" /><text x="660" y="502.2" text-anchor="middle" fill="#2e7d32" font-size="11" >✓ side hole</text><circle cx="360" cy="440" r="18" fill="#c9ced4" stroke="#6b7278" stroke-width="1.3" /><circle cx="360" cy="440" r="10" fill="#2e9e4f" stroke="#6b7278" stroke-width="1.3" /><text x="360" y="476" text-anchor="middle" fill="#222" font-size="11" >START</text><circle cx="430" cy="440" r="18" fill="#c9ced4" stroke="#6b7278" stroke-width="1.3" /><circle cx="430" cy="440" r="10" fill="#e0a11b" stroke="#6b7278" stroke-width="1.3" /><text x="430" y="476" text-anchor="middle" fill="#222" font-size="11" >HOLD</text><circle cx="500" cy="440" r="18" fill="#c9ced4" stroke="#6b7278" stroke-width="1.3" /><circle cx="500" cy="440" r="10" fill="#2f7de0" stroke="#6b7278" stroke-width="1.3" /><text x="500" y="476" text-anchor="middle" fill="#222" font-size="11" >HOME</text><path d="M360 422L360 400L545 400L560 380" fill="none" stroke="#8a9097" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M430 422L430 393L545 393L560 371.6" fill="none" stroke="#8a9097" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M500 422L500 386L545 386L560 363.2" fill="none" stroke="#8a9097" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round" /><path d="M262 374L262 320" fill="none" stroke="#222" stroke-width="3" stroke-linejoin="round" stroke-linecap="round" /><path d="M226 284L182 284L162 284" fill="none" stroke="#222" stroke-width="3" stroke-linejoin="round" stroke-linecap="round" /><text x="156" y="270" text-anchor="end" fill="#222" >Mill power</text><path d="M100 284L162 284" stroke="#222" stroke-width="3" fill="none" /><path d="M530 170h44a10 10 0 0 1 10 10v22a10 10 0 0 0 10 10h3v38" fill="none" stroke="#c62828" stroke-width="7" stroke-opacity=".75"/><circle cx="579" cy="176" r="24" fill="none" stroke="#c62828" stroke-width="2" stroke-dasharray="5 3"/><path d="M600 160L640 130" stroke="#c62828" stroke-width="1.2" fill="none" /><rect x="610.3" y="110.6" width="107.4" height="19.2" fill="#fff" stroke="#c62828" stroke-width="1.2" rx="3" /><text x="664" y="124.4" text-anchor="middle" fill="#c62828" font-size="12" >⚠ bends to 8 mm</text></svg>
\ No newline at end of file
```
