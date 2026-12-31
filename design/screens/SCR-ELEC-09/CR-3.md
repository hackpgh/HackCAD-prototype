---
id: SCR-ELEC-09.CR-3
target: SCR-ELEC-09
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): rows and limits as the panel shows them, with the sentence that the check does not certify a machine; mockup redrawn"
pins: [definition@0.12.4]
from: 84b760743fbd
to: 2cb488e10365
---

## Clauses

@ E1 edit
~ Result list | the last check | errors (red), warnings [-(amber)-]{+(amber), what was not checked,+} and passes (green), each with one sentence and the name of the module
@ E2 edit
~ E-stop row | each emergency stop | "The E-stop breaks the mill's power through the relay." or [-"The E-stop only tells the ESP32. It-]{+"It+} must cut motor power itself, or through a [-relay."-]{+relay.";+} [-Not-]{+without+} [-built-]{+an+} [-yet-]{+emergency+} [-(#123)-]{+stop the row reads "Not checked"+}
@ E3 edit
~ Battery checklist | each battery[- pocket-] | "Protected cell", "Fuse fitted", "No sharp edges near the pocket", each to be [-ticked. Not built yet (#123)-]{+ticked+}
@ E4 replace
- Cable row | each cable | "Display cable bends to 8 mm. It needs at least 12 mm." Not built yet (#123)
+ Cable row | each cable | a bend that is too tight with both radii, a part that the cable goes through, and what is missing to check it
@ E6 edit
~ Cable chain | the moving cable | length, links, bend radius and the travel it [-covers. Not built yet (#123)-]{+covers+}
@ E7 insert after E6
+ Limits | the last check | "This check helps you to find mistakes. It does not certify a machine.", and what was not looked at
@ S2 edit
~ state all clear: → "No problems [-found."-]{+found.", followed by how many things could not be checked+}
@ S3 edit
~ state checklist open: a battery is not confirmed → amber "Battery: [-2-]{+1+} of 3 points [-to confirm". Not built yet (#123)-]{+confirmed"+}
@ I1 edit
~ entry: Design check in the Electronics tools with the 3D view open and a [-module-]{+module, a circuit or a battery+} in the project; with a board open the same tool checks the board (SCR-ELEC-03)
@ I3 edit
~ ticking a battery point records it in the project; changing the battery clears the [-ticks. Not built yet (#123)-]{+ticks+}
@ A1 edit
~ rows give their level as a word ("Error", "Warning", {+"Not checked", +}"OK") as well as a colour

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -46,2 +46,6 @@
     Text("1 problem found.")
+    HBoxLayout(spacing: 5) {
+      Text("This check helps you to find mistakes. It does not certify a machine. Not checked: a short circuit, a wrong voltage on a pin and what a wire can carry; whether the E-stop stays pressed in; the first bit of a cable at each plug.").frame(maxWidth: .infinity).id("E7")
+      Callout(7)
+    }
     Spacer()
@@ -58,3 +62,3 @@
       VBoxLayout(spacing: 8) {
-        Finding(level: "Warning", line: "Battery: 2 of 3 points to confirm")
+        Finding(level: "Warning", line: "Battery: 1 of 3 points confirmed")
         CheckBox("Protected cell", checked: true); CheckBox("Fuse fitted"); CheckBox("No sharp edges near the pocket")
@@ -68,9 +72,3 @@
       VBoxLayout(spacing: 6) {
-        Label("Cable chain").bold()
-        FormLayout {
-          FormRow("Length:") { Label("338 mm") }
-          FormRow("Links:") { Label("23") }
-          FormRow("Bend radius:") { Label("28 mm") }
-          FormRow("Travel covered:") { Label("500 mm") }
-        }
+        Finding(level: "OK", line: "Motor cable is in a cable chain: 360 mm long, 36 links, bent to 28 mm, for 500 mm of travel.")
       }
@@ -80,2 +78,5 @@
   }
+  OtherState(when: "When the circuit has a motor and no E-stop", width: 330) {
+    Finding(level: "Not checked", line: "There is no E-stop in the circuit, so nothing breaks the power of the mill motor in an emergency.")
+  }
   OtherState(when: "When something changed since the check", width: 330) {
@@ -84,3 +85,3 @@
   }
-  OtherState(when: "If the E-stop were wired to a pin only", width: 330) {
+  OtherState(when: "When the E-stop is wired to a pin only", width: 330) {
     Finding(level: "Error", line: "The E-stop only tells the ESP32. It must cut motor power itself, or through a relay.")
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Design check looks at the project's electronics for things that are unsafe or will not fit. Every finding is one plain sentence that can be clicked.
+Design check looks at the project's electronics for things that could hurt somebody or will not fit. Every finding is one plain sentence that can be clicked. The check helps to find mistakes; it does not certify a machine, and it says what it did not look at.
```
