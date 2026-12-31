---
id: DLG-MOTION-02.CR-2
target: DLG-MOTION-02
kind: revision
version: pending
date: 2026-12-30
issue: "#110"
summary: "As built: the belt drive with its slot and stock loop, the motor at a rail end and the belt of a link (#110)"
pins: [definition@0.12.4]
from: 153426b76f81
to: e0ffaf3d1fe3
---

## Clauses

@ E1 edit
~ Pulley, Idler, Clamp on | picks | Three picks in order, each named when it is [-made-]{+made; a click on a name picks that one again+}
@ E2 edit
~ Belt | [-library-]{+member+} | [-Open-]{+"Open+} belt with [-clamp,-]{+clamp",+} or [-Closed-]{+"Closed+} [-loop-]{+loop", which needs no clamp when the idler turns a shaft+}
@ E4 edit
~ Length | result | [-Loop-]{+"Loop+} [-1,370-]{+1370+} [-mm,-]{+mm"+} and [-Buy-]{+"Buy+} [-1,450-]{+1450+} [-mm-]{+mm", or "Buy the closed loop of 232 mm"+}
@ E5 edit
~ For the firmware | motor and microstepping | [-"80-]{+"80.00+} steps per mm" with a [-microstepping-]{+"Microstepping"+} list, 1/16 by default
@ E6 edit
~ Idler move | closed loop | "Move the idler 2.0 mm away from the motor" with [-Move-]{+"Move+} [-it-]{+it"+}
@ E7 insert after E6
+ Closed loop of | closed loop | The nearest closed loop of the library, or the length of one that the member has
@ E8 insert after E7
+ Idler slot ± | closed loop | How far the idler can be moved to each side; a loop that needs more is refused. Empty: nothing is refused
@ S2 edit
~ state not lined up: → "The pulleys are 3 mm out of line" with [-Line-]{+"Line+} up [-pulleys-]{+pulleys", which moves the idler along its shaft+}
@ S3 edit
~ state blocked: → [-the-]{+"The+} [-part-]{+belt+} [-that-]{+runs into Post, drawn in red.";+} the belt [-passes-]{+can+} [-through-]{+still+} [-is-]{+be+} [-named and drawn in red-]{+made+}
@ I1 replace
- entry: Belt drive in the Motion tools or the Links menu
+ entry: "Belt drive" in the Links menu, or "Change the belt" at its link, where the pulleys and the clamp are fixed

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,3 +7,3 @@
   Titled(title: "camera slider") {
-    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Belt 1,370 mm", hint: "Click the pulley, then the idler, then where the belt clamps") tools: {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Belt 1370 mm", hint: "Click the pulley, then the idler, then where the belt clamps") tools: {
       AssemblyTools(on: "Links ▾")
@@ -42,3 +42,3 @@
           Label("Length").frame(width: 50)
-          VStack(alignment: .leading, spacing: 4) { Text("Loop 1,370 mm"); Text("Buy 1,450 mm").bold() }.id("E4")
+          VStack(alignment: .leading, spacing: 4) { Text("Loop 1370 mm"); Text("Buy 1450 mm").bold() }.id("E4")
           Callout(4)
@@ -48,3 +48,3 @@
         VStack(alignment: .leading, spacing: 6) {
-          Text("80 steps per mm").bold()
+          Text("80.00 steps per mm").bold()
           HStack(spacing: 6) { Label("Microstepping"); ComboBox(items: ["1/8", "1/16", "1/32"], currentText: "1/16").frame(width: 80) }
@@ -62,2 +62,4 @@
     HStack(spacing: 8) { Label("Belt").frame(width: 50); ComboBox(items: ["Open belt with clamp", "Closed loop"], currentText: "Closed loop").frame(width: 170) }
+    HStack(spacing: 8) { Label("Closed loop of").frame(width: 100); LineEdit("240 mm").frame(width: 84).id("E7"); Callout(7) }
+    HStack(spacing: 8) { Label("Idler slot ±").frame(width: 100); LineEdit("5 mm").frame(width: 84).id("E8"); Callout(8) }
     HStack(spacing: 8) { HStack(spacing: 8) { Text("Move the idler 2.0 mm away from the motor"); PushButton("Move it") }.id("E6"); Callout(6) }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Three clicks give a belt that fits, its length and the numbers for the firmware.
+
+A slot is asked for and not read from the model, because a hole in a plate does not say what may move in it.
```
