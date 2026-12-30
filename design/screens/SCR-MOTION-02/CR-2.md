---
id: SCR-MOTION-02.CR-2
target: SCR-MOTION-02
kind: revision
version: pending
date: 2026-12-30
issue: 108
summary: "as built (#108): lists of joints, sizes and ratio, the Motor entry, Run and Stop, repairing a link; Check mesh, Drive this gear and the rail-end snap are not built"
pins: [definition@0.12.4]
from: 5eb08c08febc
to: 58af1c72f79e
---

## Clauses

@ E1 replace
- Links menu | - | Gear pair, Belt drive, Lead screw, and Rack and pinion
+ Links menu | while a joint turns or slides | "Gear pair", "Belt drive", "Lead screw", "Rack and pinion", and "Motor", which drives a joint without a link
@ E2 replace
- Link details | link | The parts, the ratio or travel per turn, and Reverse direction
+ Link details | link | "Driver" and "Driven" as lists of the joints that fit, the sizes that the kind needs, such as "Belt pitch" and "Driver teeth", "Ratio", and "Reverse direction"
@ E3 edit
~ For the firmware | [-motor-]{+link+} | [-Steps-]{+"80.00 steps+} per [-mm-]{+mm"+} or per degree, with [-microstepping-]{+"Steps per turn" of the motor and "Microstepping"+}
@ E4 edit
~ Drive | [-motor-]{+link+} or joint | [-Speed-]{+"Add+} [-from-]{+a motor" or "Delete motor";+} the [-part,-]{+speed of a motor,+} such as 60 rpm, [-editable,-]{+"from the part" or typed,+} with{+ "Run"; and+} a Turn handle to move [-it-]{+the joint+} by hand
@ E5 edit
~ Drive together | [-several-]{+driver+} [-screws-]{+of a link+} | Ties [-screws-]{+more joints, such as the second screw of a gantry,+} to one motion
@ E6 edit
~ Check mesh | gear link | Runs one full turn and [-reports-]{+reports. Not built yet (#109)+}
@ E7 edit
~ Drive this gear | gear's right-click menu | Motor list, with the slot length, ±1.5 mm by [-default-]{+default. Not built yet (#109)+}
@ E8 edit
~ Rail-end snap | motor near a rail | Belt side: Front or Back, and a dimension that can be dragged or [-typed-]{+typed. Not built yet (#110)+}
@ S2 edit
~ state incomplete: a linked joint was deleted → red triangle with [-Repair-]{+"Repair"+} or [-Delete-]{+"Delete+} [-link-]{+link", and nothing to drive+}
@ S3 edit
~ state loop: the new link would fight another → "This joint is already driven by Belt [-drive"-]{+drive."+} and it is not added
@ S4 insert after S3
+ state running: a motor runs → "Stop" in place of "Run", the parts move in the view, and Esc or a limit ends it where it stands, as one step of undo
@ S5 insert after S4
+ state stopped: the parts cannot move further → the handle stops there and a line names the joint and its limit
@ I1 edit
~ entry: click a link in the Joints list, {+Drive joint in the menu of a joint there, +}or the Links menu
@ I2 insert after I1
+ A new link is added by OK, and the panel stays open to try it; a change of a link that is there counts at once, each as one step of undo
@ I3 insert after I2
+ The Turn handle goes round as often as wanted; on a joint that slides one turn moves the part 10 mm (1/2 in)
@ A1 edit
~ The Turn handle has a number field beside {+it, and the arrow keys turn +}it

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -13,3 +13,3 @@
   Titled(title: "camera slider") {
-    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Gear pair", hint: "Drag the pinion to turn the table") tools: {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Gear pair", hint: "Drag the Turn handle round to move the parts, or type a value · Esc closes the panel") tools: {
       AssemblyTools(on: "Links ▾")
@@ -27,6 +27,6 @@
       .frame(maxHeight: .infinity)
-      Label("Joints")
+      Label("Joints of the assembly")
       VStack(alignment: .leading, spacing: 2) {
         JointRow(mark: "slider", name: "Carriage on Rail", detail: "Slider · 0 to 500 mm")
-        JointRow(mark: "revolute", name: "Pinion on Carriage", detail: "Revolute · No limit")
+        JointRow(mark: "revolute", name: "Pinion 20T on Carriage", detail: "Revolute · No limit")
         JointRow(mark: "revolute", name: "Pan table on Carriage", detail: "Revolute · −45° to 45°")
@@ -40,3 +40,3 @@
         HStack(alignment: .top, spacing: 6) {
-          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Gear pair"); PopupRow(line: "Belt drive"); PopupRow(line: "Lead screw"); PopupRow(line: "Rack and pinion") }
+          VStack(alignment: .leading, spacing: 0) { PopupRow(line: "Gear pair"); PopupRow(line: "Belt drive"); PopupRow(line: "Lead screw"); PopupRow(line: "Rack and pinion"); Separator(); PopupRow(line: "Motor") }
             .frame(width: 140).background(.surface).border(.separator).id("E1")
@@ -61,5 +61,7 @@
           FormLayout {
-            FormRow("Driver:") { LineEdit("Pinion 20T").frame(width: 190) }
-            FormRow("Driven:") { LineEdit("Pan gear 60T").frame(width: 190) }
-            FormRow("Ratio:") { LineEdit("3 : 1").frame(width: 190) }
+            FormRow("Driver") { ComboBox(items: ["Pinion 20T on Carriage"], currentText: "Pinion 20T on Carriage").frame(width: 170) }
+            FormRow("Driven") { ComboBox(items: ["Pan table on Carriage"], currentText: "Pan table on Carriage").frame(width: 170) }
+            FormRow("Driver teeth") { LineEdit("20").frame(width: 80) }
+            FormRow("Driven teeth") { LineEdit("60").frame(width: 80) }
+            FormRow("Ratio") { Text("3 : 1") }
           }
@@ -74,2 +76,3 @@
           Text("26.67 steps per degree").bold()
+          HStack(spacing: 6) { Label("Steps per turn"); LineEdit("200").frame(width: 80) }
           HStack(spacing: 6) { Label("Microstepping"); ComboBox(items: ["1/8", "1/16", "1/32"], currentText: "1/16").frame(width: 80) }
@@ -80,4 +83,4 @@
         VStack(alignment: .leading, spacing: 8) {
-          HStack(spacing: 6) { Label("Motor").frame(width: 50); Text("NEMA 17") }
-          HStack(spacing: 6) { Label("Speed").frame(width: 50); LineEdit("60 rpm").frame(width: 90); Text("from the part").foregroundStyle(.secondary) }
+          PushButton("Delete motor")
+          HStack(spacing: 6) { Label("Speed").frame(width: 50); LineEdit("60 rpm").frame(width: 90); Text("from the part").foregroundStyle(.secondary); PushButton("Run") }
           HStack(spacing: 6) { Label("Turn").frame(width: 50); Dial(value: 45, maximum: 360, notchesVisible: true); LineEdit("45°").frame(width: 70) }
@@ -85,2 +88,3 @@
         .id("E4")
+        PushButton("Delete link")
         Spacer()
@@ -99,6 +103,6 @@
           Text("Lead screw").bold()
-          Text("Screws: left and right"); Text("8 mm per turn")
-          HStack(spacing: 6) { CheckBox("Drive together", checked: true).id("E5"); Callout(5) }
+          Text("Driver: left screw · Together with right screw"); Text("8 mm per turn")
+          HStack(spacing: 6) { PushButton("Drive together ▾").id("E5"); Callout(5) }
           Separator()
-          Text("For the firmware").bold(); Text("400 steps per mm")
+          Text("For the firmware").bold(); Text("400.00 steps per mm")
         }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,5 @@
 Everything about how one movement drives another, and the numbers that the firmware needs.
+
+It is a panel in the place of the properties, never a window, so that the parts stay in sight and can be moved while a size is changed.
+A motor runs only until it is stopped, and what it did can be undone in one step. Setting a speed is not needed to try a mechanism: the
+Turn handle moves any joint that turns or slides.
```
