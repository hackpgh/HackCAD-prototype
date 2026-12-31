---
id: SCR-MOTION-02.CR-4
target: SCR-MOTION-02
kind: revision
version: pending
date: 2026-12-30
issue: "#110"
summary: "As built: the belt drive with its slot and stock loop, the motor at a rail end and the belt of a link (#110)"
pins: [definition@0.12.4]
from: 84a4b9052468
to: 43889b516212
---

## Clauses

@ E1 edit
~ Links menu | while a joint turns or slides | "Gear pair", "Belt drive", {+which opens DLG-MOTION-02, "Belt between two joints", +}"Lead screw", "Rack and pinion", and "Motor", which drives a joint without a link
@ E8 replace
- Rail-end snap | motor near a rail | Belt side: Front or Back, and a dimension that can be dragged or typed. Not built yet (#110)
+ Rail-end snap | motor put down near the end of a rail, or "Set beside a rail end…" in its menu in the tree | "Belt side" with "Front" or "Back", "From the rail end" and "From the rail centre", which can be typed or dragged in the view, and "Add pulley GT2 20T"
@ E9 insert after E8
+ Belt | link with a real belt | "The belt is 1370 mm long. Buy 1450 mm." with what is wrong with it now, and "Change the belt", which opens DLG-MOTION-02

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -40,3 +40,3 @@
         HStack(alignment: .top, spacing: 6) {
-          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Gear pair"); PopupRow(line: "Belt drive"); PopupRow(line: "Lead screw"); PopupRow(line: "Rack and pinion"); Separator(); PopupRow(line: "Motor") }
+          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Gear pair"); PopupRow(line: "Belt drive"); PopupRow(line: "Belt between two joints"); PopupRow(line: "Lead screw"); PopupRow(line: "Rack and pinion"); Separator(); PopupRow(line: "Motor") }
             .frame(width: 140).background(.surface).border(.separator).id("E1")
@@ -120,2 +120,3 @@
           HStack(spacing: 8) { Label("From the rail centre"); LineEdit("64 mm").frame(width: 84) }
+          CheckBox("Add pulley GT2 20T", checked: true)
         }
@@ -125,2 +126,8 @@
     }
+    OtherState(when: "A link with a real belt", width: 300) {
+      VStack(alignment: .leading, spacing: 9) {
+        HStack(spacing: 8) { Text("Belt drive").bold(); Callout(9) }
+        VStack(alignment: .leading, spacing: 9) { Text("The belt is 1370 mm long. Buy 1450 mm."); PushButton("Change the belt") }.id("E9")
+      }
+    }
   }
```
