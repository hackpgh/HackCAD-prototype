---
id: SCR-ELEC-07.CR-2
target: SCR-ELEC-07
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the wiring list and the pin map as views of the circuit, where the lengths and the abilities come from, lists of pins that fit in place of a click on the board, the limits of a pasted list, and what the circuit keeps of a loose wire and a name in code (#120)"
pins: [definition@0.12.4]
from: 973d799dfd6d
to: 3078397b6779
---

## Clauses

@ E1 edit
~ Pin table | the controller's pins | pin, what it can do ("digital", "analog", [-"I²C"),-]{+"I²C data"),+} what it is wired to, and its name in code
@ E2 edit
~ Preset | "2-axis stepper controller", "Emulator controls" | fills the [-table;-]{+table in one step as soon as it is chosen;+} every pin can still be changed
@ S2 replace
- state pin used twice: → both rows are red with "GPIO 8 is already used by LED DIN."
+ state pin in use: → the lists offer only pins that are free, so a pin is not given twice here; an assignment that names it all the same is refused with "GPIO 8 is already used by LS1 DIN (LED strip)." and the free pins that fit; a wire drawn in Wiring may join a pin in use, and the row then shows the first part "and 1 more"
@ S3 edit
~ state pin cannot do it: → "GPIO 34 is input only. [-The-]{+D1+} [-LED-]{+(LED, red, 5 mm)+} needs an output." and the pin is not [-assigned-]{+assigned; the lists offer pins that fit only, so this is said in Wiring and for a pasted line+}
@ I2 edit
~ pick a pin from a list of pins that fit, [-or-]{+from+} [-click-]{+both+} [-it-]{+sides:+} [-on-]{+Wired to for+} the [-board-]{+chosen pin of the controller, Goes to for the chosen pin of a part+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(type: "Electronics", units: "mm · 0.01", selected: "22 to route", hint: "Blue dashed lines are connections still to route") tools: {
+AppWindow(type: "Electronics", units: "mm · 0.01", selected: "22 to route", hint: "Choose a pin in the table, then what it is wired to. Or choose a preset.") tools: {
   ToolSets()
@@ -45,4 +45,4 @@
         ["GPIO 7", "digital", "Select", "BTN_SELECT"],
-        ["GPIO 2", "digital, I²C", "ADC SDA", "ADC_SDA"],
-        ["GPIO 3", "digital, I²C", "ADC SCL", "ADC_SCL"]
+        ["GPIO 2", "digital, I²C data", "ADC SDA", "ADC_SDA"],
+        ["GPIO 3", "digital, I²C clock", "ADC SCL", "ADC_SCL"]
       ], selection: [0], rowHeaders: false).frame(maxWidth: .infinity).id("E1")
@@ -55,3 +55,3 @@
   VBoxLayout(spacing: 9) {
-    Label("Pin map · Pi Zero 2 W").bold()
+    Label("Pin map").bold()
     HBoxLayout(spacing: 6) { Label("Preset:"); ComboBox(items: ["2-axis stepper controller", "Emulator controls"], currentText: "Emulator controls").id("E2"); Callout(2) }
@@ -69,5 +69,8 @@
     Label("GPIO 5").bold()
-    HBoxLayout(spacing: 6) { Label("Wired to:"); ComboBox(items: ["D-pad up"], currentText: "D-pad up") }
-    HBoxLayout(spacing: 6) { Label("Name in code:").frame(width: 84); LineEdit("DPAD_UP").id("E6"); Callout(6) }
-    Separator()
+    HBoxLayout(spacing: 6) { Label("Wired to"); ComboBox(items: ["D-pad up"], currentText: "D-pad up") }
+    HBoxLayout(spacing: 6) { Label("Name in code").frame(width: 84); LineEdit("DPAD_UP").id("E6"); Callout(6) }
+    Label("Connect a part").bold()
+    HBoxLayout(spacing: 6) { Label("Part").frame(width: 52); ComboBox(items: ["Choose a pin", "Thumbstick VR1"], currentText: "Choose a pin") }
+    HBoxLayout(spacing: 6) { Label("Goes to").frame(width: 52); ComboBox(items: [""], currentText: "") }
+    HBoxLayout(spacing: 6) { PushButton("Connect").disabled(); Spacer() }
     HBoxLayout(spacing: 6) { PushButton("Export as Arduino header").id("E5"); Callout(5); Spacer() }
@@ -80,2 +83,13 @@
   RollbackBar()
+} states: {
+  OtherState(when: "No controller", width: 260) { Text("Place a controller first, for example an ESP32 DevKit.") }
+  OtherState(when: "Several controllers", width: 260) { HBoxLayout { Label("Controller"); ComboBox(items: ["U1", "U2"], currentText: "U1") } }
+  OtherState(when: "No free analog pin for a part", width: 260) {
+    VBoxLayout(spacing: 6) { Text("No free analog pin. Add an ADC."); HBoxLayout { PushButton("Add"); Spacer() } }
+  }
+  OtherState(when: "Two names are equal", width: 420) {
+    TableView(columns: ["Pin", "What it can do", "Wired to", "Name in code"], rows: [
+      ["D2", "digital", "S1 pin 1", "LAMP"], ["D9", "digital, PWM", "D1 anode", "LAMP"]
+    ], rowHeaders: false).foregroundStyle(.red)
+  }
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The pin map says which controller pin each part uses. Presets fill it for common set-ups, so nobody has to know GPIO, ADC or I²C to get started.
+The pin map says which controller pin each part uses. Presets fill it for common set-ups, so nobody has to know GPIO, ADC or I²C to get started. What a pin can do is copied from the maker's papers of the board; what they do not say is left out.
```
