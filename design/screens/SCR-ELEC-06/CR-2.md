---
id: SCR-ELEC-06.CR-2
target: SCR-ELEC-06
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the wiring list and the pin map as views of the circuit, where the lengths and the abilities come from, lists of pins that fit in place of a click on the board, the limits of a pasted list, and what the circuit keeps of a loose wire and a name in code (#120)"
pins: [definition@0.12.4]
from: 9a200d72dcb0
to: 47a123a5682b
---

## Clauses

@ E1 edit
~ Connection rows | the [-netlist's -]connections [-between-]{+of+} [-modules-]{+the circuit that no board makes+} | from, to, net, length and "with spare"
@ E4 edit
~ Wires in the model | — | thin lines in the net's [-colour;-]{+colour,+} [-can-]{+along+} [-be-]{+the+} [-hidden-]{+body that both parts are on or straight; the check box Show wires hides them+}
@ E5 edit
~ Total | all rows | "7 connections · 2.9 m with [-spare"-]{+spare", and how many have no length+}
@ E7 edit
~ Length field | the routed length | typing a value replaces it and marks it [-"typed"-]{+"typed", until Work the length out measures it again+}
@ S2 edit
~ state preset incomplete: a part the preset needs is missing → "This preset needs 2 stepper drivers. The project has 1." with Add from [-library-]{+library, and with Connect them once the part is there+}
@ I2 edit
~ click a pin on a module, then another pin; the row is [-added-]{+added; where parts have several pins at one place, a list asks which; Esc drops the first pin, and Esc again ends the tool+}
@ I3 edit
~ a row can be [-deleted;-]{+deleted with Delete connection or the Delete key;+} hovering{+ or choosing+} a row highlights its wire
@ I4 edit
~ exit: the rows appear in the [-BOM-]{+parts list by colour+} with 10% [-spare-]{+spare, and in `wiring-list.csv` of the export by process+}
@ A1 edit
~ pins can be picked [-from a list -]by name{+ from the lists From and To of New connection+} instead of in the model

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "7 connections", hint: "Click a pin, then where it goes.") tools: {
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click a pin, then where it goes. Or choose a preset.") tools: {
   HBoxLayout(spacing: 0) { ToolButton("Model"); ToolButton("Motion"); ToolButton("Electronics", checked: true) }
@@ -22,3 +22,2 @@
     TreeWidgetItem("Mounting plate") { ProcessChip(process: "print") }
-    TreeWidgetItem("Wiring (7)").selected()
   }
@@ -35,10 +34,10 @@
       }
-      TableView(columns: ["From", "To", "Net", "Length", "With spare", "Cable path"], rows: [
-        ["Slide motor", "Driver 1 OUT", "SLIDE", "0.45 m", "0.50 m", "Free cable"],
-        ["Pan motor", "Driver 2 OUT", "PAN", "0.95 m · typed", "1.05 m", "Cable chain"],
-        ["Limit switch", "ESP32 GPIO 34", "HOME", "0.75 m", "0.83 m", "Free cable"],
-        ["12 V jack", "Buck IN", "12V", "0.12 m", "0.13 m", "Free cable"],
-        ["Buck OUT", "ESP32 5V", "5V", "0.10 m", "0.11 m", "Free cable"],
-        ["Driver 1 STEP", "ESP32 GPIO 26", "SLIDE_STEP", "0.13 m", "0.14 m", "Free cable"],
-        ["Driver 2 STEP", "ESP32 GPIO 27", "PAN_STEP", "0.13 m", "0.14 m", "Free cable"]
+      TableView(columns: ["From", "To", "Net", "Length", "With spare"], rows: [
+        ["Slide motor", "Driver 1 OUT", "SLIDE", "0.45 m", "0.50 m"],
+        ["Pan motor", "Driver 2 OUT", "PAN", "0.95 m · typed", "1.05 m"],
+        ["Limit switch", "ESP32 GPIO 34", "HOME", "0.75 m", "0.83 m"],
+        ["12 V jack", "Buck IN", "12V", "0.12 m", "0.13 m"],
+        ["Buck OUT", "ESP32 5V", "5V", "0.10 m", "0.11 m"],
+        ["Driver 1 STEP", "ESP32 GPIO 26", "SLIDE_STEP", "0.13 m", "0.14 m"],
+        ["Driver 2 STEP", "ESP32 GPIO 27", "PAN_STEP", "0.13 m", "0.14 m"]
       ], selection: [1]).id("E1")
@@ -54,10 +53,11 @@
     HBoxLayout(spacing: 6) { PushButton("Paste pin list").id("E3"); Callout(3); Spacer() }
-    Separator()
-    Label("Pan motor to Driver 2").bold()
-    Text("The pan motor moves. How does its cable travel?")
-    HBoxLayout(spacing: 6) {
-      VBoxLayout(spacing: 7) { RadioButton("Free cable"); RadioButton("Cable chain", checked: true) }.id("E6")
-      Callout(6); Spacer()
-    }
-    HBoxLayout(spacing: 6) { Label("Length:"); LineEdit("0.95 m").frame(width: 110).id("E7"); Text("typed").italic().frame(width: 40); Callout(7); Spacer() }
+    CheckBox("Show wires", checked: true)
+    Label("Pan motor to Driver 2 OUT").bold()
+    HBoxLayout(spacing: 6) { Label("Length"); LineEdit("950").frame(width: 110).id("E7"); Text("typed").italic().frame(width: 40); Callout(7); Spacer() }
+    HBoxLayout(spacing: 6) { PushButton("Work the length out"); Spacer() }
+    HBoxLayout(spacing: 6) { PushButton("Delete connection"); Spacer() }
+    Label("New connection").bold()
+    HBoxLayout(spacing: 6) { Label("From").frame(width: 36); ComboBox(items: ["", "Limit switch C"], currentText: "") }
+    HBoxLayout(spacing: 6) { Label("To").frame(width: 36); ComboBox(items: ["", "ESP32 GPIO 34"], currentText: "") }
+    HBoxLayout(spacing: 6) { PushButton("Connect").disabled(); Spacer() }
     Spacer()
@@ -68,2 +68,32 @@
   RollbackBar()
+} states: {
+  OtherState(when: "A preset lacks a part", width: 260) {
+    VBoxLayout(spacing: 6) {
+      Text("This preset needs 2 stepper drivers. The project has 1.")
+      HBoxLayout { PushButton("Add from library"); Spacer() }
+    }
+  }
+  OtherState(when: "The parts of the preset are there now", width: 260) {
+    VBoxLayout(spacing: 6) { Text("All parts of the preset are there now."); HBoxLayout { PushButton("Connect them"); Spacer() } }
+  }
+  OtherState(when: "Several pins at one place", width: 150) { Label("Which pin?"); Label("GPIO 8"); Label("GPIO 9") }
+  OtherState(when: "A pin list was pasted", width: 560) {
+    VBoxLayout(spacing: 6) {
+      TableView(columns: ["Line", "From", "To", "Net", "Result"], rows: [
+        ["1", "U1 GPIO 4", "U2 AIN1", "", "Good"],
+        ["2", "U1 GPIO 5", "U2 AIN2", "", "Good"],
+        ["3", "ESP23 GPIO 8", "LS1 DIN", "", "No part called ESP23. Did you mean ESP32?"]
+      ], rowHeaders: false)
+      HBoxLayout { Spacer(); PushButton("Cancel"); PushButton("Add 2 connections") }
+    }
+  }
+  OtherState(when: "One end moves (planned)", width: 260) {
+    VBoxLayout(spacing: 6) {
+      Text("The pan motor moves. How does its cable travel?")
+      HBoxLayout(spacing: 6) {
+        VBoxLayout(spacing: 7) { RadioButton("Free cable"); RadioButton("Cable chain", checked: true) }.id("E6")
+        Callout(6); Spacer()
+      }
+    }
+  }
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The wiring list is the record of what connects to what between ready-made modules, with a length for every wire.
+The wiring list is the record of what connects to what between ready-made modules, with a length for every wire. It is worked out from the circuit of the project, so nothing has to be kept in step by hand.
```
