---
id: SCR-ELEC-09.CR-2
target: SCR-ELEC-09
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Design check of modules as built: rows name the module, a module in no case is not checked, out of date has Run again; E-stop, battery and cables are not built yet (#121)"
pins: [definition@0.12.4]
from: 83aa3147cc76
to: 84b760743fbd
---

## Clauses

@ E1 edit
~ Result list | the last check | errors (red), warnings (amber) and passes (green), each with one sentence{+ and the name of the module+}
@ E2 edit
~ E-stop row | each emergency stop | "The E-stop breaks the mill's power through the relay." or "The E-stop only tells the ESP32. It must cut motor power itself, or through a relay."{+ Not built yet (#123)+}
@ E3 edit
~ Battery checklist | each battery pocket | "Protected cell", "Fuse fitted", "No sharp edges near the pocket", each to be [-ticked-]{+ticked. Not built yet (#123)+}
@ E4 edit
~ Cable row | each cable | "Display cable bends to 8 mm. It needs at least 12 mm."{+ Not built yet (#123)+}
@ E5 replace
- Clearance row | parts inside a body | "3 mm clear around every part" and "USB port lines up with the side hole"
+ Clearance row | each module inside a body, and each of its ports | "3 mm clear around every part" and "USB port lines up with the side hole"; an error "Touches a part or cuts into it"; warnings for a gap that is too small, a port off the middle of its hole by more than 1 mm, and a wall without a hole before a port. A module that is in no case reads "Not checked"
@ E6 edit
~ Cable chain | the moving cable | length, links, bend radius and the travel it [-covers-]{+covers. Not built yet (#123)+}
@ S1 replace
- state not run: → "Click Design check."
+ state not run: → the check runs as soon as Design check is clicked, so this state is not shown
@ S3 edit
~ state checklist open: a battery is not confirmed → amber "Battery: 2 of 3 points to [-confirm"-]{+confirm". Not built yet (#123)+}
@ S4 edit
~ state out of date: the project changed since the check → "Out of [-date"-]{+date: something changed since this check."+} with [-Run-]{+"Run+} [-again-]{+again"+}
@ I1 replace
- entry: Design check in the Electronics tools
+ entry: Design check in the Electronics tools with the 3D view open and a module in the project; with a board open the same tool checks the board (SCR-ELEC-03)
@ I2 edit
~ clicking a row selects the [-part-]{+module+} and zooms to [-it-]{+the place+}
@ I3 edit
~ ticking a battery point records it in the project; changing the battery clears the [-ticks-]{+ticks. Not built yet (#123)+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -37,4 +37,4 @@
         VBoxLayout(spacing: 9) {
-          Finding(level: "OK", line: "3 mm clear around every part")
-          Finding(level: "OK", line: "USB port lines up with the side hole")
+          Finding(level: "OK", line: "3 mm clear around every part (ESP32 DevKit)")
+          Finding(level: "OK", line: "USB port lines up with the side hole (ESP32 DevKit)")
         }
@@ -45,3 +45,5 @@
     .id("E1")
+    Text("1 problem found.")
     Spacer()
+    HBoxLayout { Spacer(); PushButton("Close") }
   }
@@ -78,2 +80,6 @@
   }
+  OtherState(when: "When something changed since the check", width: 330) {
+    Text("Out of date: something changed since this check.")
+    HBoxLayout { PushButton("Run again"); Spacer(); PushButton("Close") }
+  }
   OtherState(when: "If the E-stop were wired to a pin only", width: 330) {
```
