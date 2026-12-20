---
id: SCR-MODEL-09.CR-2
target: SCR-MODEL-09
kind: correction
version: 0.15.8
date: 2026-12-20
issue: "#45"
summary: "as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer"
pins: [definition@0.10.1]
from: 852cd1d520ec
to: a385658a7acf
---

## Clauses

@ E1 edit
~ Part that goes in |{+ the+} picked part or body | its size [-is-]{+only:+} [-shown:-]{+"Ø8"+} [-"608-]{+for+} [-bearing-]{+a+} [-·-]{+round+} [-Ø22".-]{+part, "40 × 20" for another.+}
@ E2 edit
~ Fit |{+ drop-down:+} Clearance, Running, Slip, [-Press |-]{+Press,+} each with its feel [-("Slides-]{+("Slip · Slides+} in by hand") [-and-]{+|+} [-its-]{+under+} [-value-]{+it+} [-("printer.slip-]{+the value: "printer.slip+} = [-0.2").-]{+0.2", or "built-in slip = 0.2" when no printer has one.+}
@ E3 replace
- Result | the size that will be made | "Ø21.95".
+ Result | the size that will be made, as a sum | "Ø8 + 0.2 per side = Ø8.4"; a press fit subtracts: "Ø8 − 0.05 = Ø7.95".
@ E4 edit
~ Gap section |{+ a toggle button in the panel and, under it, a+} magnified section of the [-gap-]{+part, the wall and the gap,+} with its size{+ and scale ("gap 0.2 mm per side · drawn 50:1")+} | opens by itself when a fit is chosen; [-can-]{+the+} [-be-]{+button+} [-closed.-]{+closes it.+}
@ E5 replace
- Test fit | button | makes a ring or peg with the same fit and opens it for printing.
+ Test fit | the panel's OK button | adds five test pieces of this fit, with gaps 0.05 mm apart around the current one, as a part of their own ("Test fit · Slip"), ready to print.
@ E6 edit
~ "Which one fitted?" | {+a +}row{+ of five gap buttons: the gaps+} of the {+last +}test [-sizes-]{+pieces+} [-after-]{+of+} [-printing-]{+this fit, else the five around the current gap+} |[- saves-] the picked [-value-]{+gap is saved+} to the [-printer.-]{+project's printer with today's date.+}
@ E7 edit
~ Source line | where the value comes from | "From Prusa MK4 · tested [-3-]{+2026-12-20",+} [-May"-]{+"From+} [-or-]{+Prusa+} [-"Default,-]{+MK4 ·+} not tested on [-this-]{+it",+} [-printer".-]{+or "Built-in default".+}
@ S2 edit
~ no part picked:{+ E1 reads+} "Click the part that goes [-in".-]{+in"; Result, the source line and E6 stay empty and Test fit is off.+}
@ S3 edit
~ shared printer profile that the member may not change: [-E6-]{+not+} [-offers-]{+built+} [-"Save-]{+(the+} [-for-]{+printer+} [-this-]{+is+} [-project-]{+the+} [-only".-]{+project's own copy).+}
@ I1 replace
- entry: Fit on the toolbar or on the menu of a hole, socket or inserted part; also the Fit field of Extrude ▸ Socket and Edge profile.
+ entry: Fit on the toolbar (3D print), with a body or a face of it selected or picked in the view; also the Part it holds field of Extrude (SCR-MODEL-05 E7), which makes a socket. No hole or inserted-part menu and no Edge profile yet.
@ I2 edit
~ saving a test result updates every use of that fit in the project, and the hint bar says how many [-("6-]{+("Saved 0.25 mm · 6+} places updated").

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Pan gear bore", hint: "Click the part that goes in") tools: {
+AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Pan gear bore", hint: "Choose the fit · Test fit makes five pieces to print · pick the one that fitted") tools: {
   PrintTools(active: "Fit")
@@ -17,14 +17,3 @@
 } viewport: {
-  ZStack(alignment: .topLeading) {
-    Viewport(picture: "SCR-MODEL-09/viewport.svg", cube: "shared/cube-iso.svg")
-    VStack {
-      FloatCard(width: 272) {
-        HStack(spacing: 6) { Text("Gap section").bold(); Callout(4); Spacer(); Text("✕") }
-        Image("SCR-MODEL-09/gap.svg").resizable().frame(width: 250, height: 130)
-        Text("Gap −0.05 mm").foregroundStyle(.secondary)
-      }
-      .id("E4")
-    }
-    .padding(12)
-  }
+  Viewport(picture: "SCR-MODEL-09/viewport.svg", cube: "shared/cube-iso.svg")
 } right: {
@@ -32,28 +21,26 @@
   VBoxLayout(spacing: 10) {
+    FormLayout {
+      FormRow("Part:") { Text("Ø22"); Spacer(); Callout(1) }.id("E1")
+      FormRow("Fit:") {
+        VStack(alignment: .leading, spacing: 4) {
+          HStack(spacing: 6) { ComboBox(items: ["Clearance · Falls in freely", "Running · Turns or slides", "Slip · Slides in by hand", "Press · Pressed in, holds"], currentText: "Press · Pressed in, holds"); Callout(2) }
+          Text("printer.press = 0.05").font(.caption).foregroundStyle(.secondary)
+        }
+      }.id("E2")
+      FormRow("Result:") { Text("Ø22 − 0.05 = Ø21.95").bold(); Spacer(); Callout(3) }.id("E3")
+    }
     VStack(alignment: .leading, spacing: 5) {
-      HStack(spacing: 6) { Text("Part that goes in:"); Callout(1) }
-      LineEdit("608 bearing · Ø22", clearButtonEnabled: true)
+      HStack(spacing: 6) { ToolButton("Gap section", checked: true); Callout(4) }
+      Image("SCR-MODEL-09/gap.svg").resizable().frame(width: 250, height: 130)
+      Text("gap 0.05 mm per side · drawn 100:1").foregroundStyle(.secondary)
     }
-    .id("E1")
-    VStack(alignment: .leading, spacing: 5) {
-      HStack(spacing: 6) { Text("Fit:"); Callout(2) }
-      VStack(alignment: .leading, spacing: 4) {
-        RadioButton("Clearance"); Text("Drops in, rattles a little · printer.clear = 0.4").font(.caption).foregroundStyle(.secondary)
-        RadioButton("Running"); Text("Turns freely without wobble · printer.run = 0.25").font(.caption).foregroundStyle(.secondary)
-        RadioButton("Slip"); Text("Slides in by hand · printer.slip = 0.2").font(.caption).foregroundStyle(.secondary)
-        RadioButton("Press", checked: true); Text("Needs a push or a vice · printer.press = −0.05").font(.caption).foregroundStyle(.secondary)
-      }
-    }
-    .id("E2")
-    FormLayout { FormRow("Result:") { Text("Ø21.95").bold(); Spacer(); Callout(3) }.id("E3") }
-    HStack(spacing: 6) { Text("From Prusa MK4 · tested 3 May").foregroundStyle(.secondary).id("E7"); Callout(7) }
-    Divider()
-    HBoxLayout(spacing: 6) { PushButton("Test fit").id("E5"); Callout(5); Spacer() }
+    .id("E4")
     VStack(alignment: .leading, spacing: 6) {
       HStack(spacing: 6) { Text("Which one fitted?").bold(); Callout(6) }
-      SegmentedControl(items: ["21.90", "21.95", "22.00", "22.05"], selection: "21.95")
+      HBoxLayout(spacing: 4) { PushButton("0.15"); PushButton("0.1"); PushButton("0.05"); PushButton("0"); PushButton("−0.05") }
     }
     .id("E6")
+    FormLayout { FormRow("From:") { Text("From Prusa MK4 · tested 2026-05-03").foregroundStyle(.secondary); Callout(7) }.id("E7") }
     Spacer()
-    OkCancel()
+    HBoxLayout(spacing: 6) { Spacer(); PushButton("Cancel"); PushButton("Test fit").id("E5"); Callout(5) }
   }
```
