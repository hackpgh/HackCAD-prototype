---
id: DLG-MOTION-01.CR-2
target: DLG-MOTION-01
kind: revision
version: pending
date: 2026-12-30
issue: "#109"
summary: "As built: opens in Assembly, says what whole teeth give, offers with the tooth size, width under More"
pins: [definition@0.12.4]
from: 580171f8d0dd
to: 443712fbabad
---

## Clauses

@ E1 replace
- Ratio | member | First field, such as 3 : 1
+ Ratio | member | First field, such as 3 : 1; when whole teeth cannot give it, a line below says "Whole teeth give 3.143 : 1 instead of 3.141 : 1, with 21 and 66 teeth." and the field keeps what was asked for
@ E2 edit
~ Tooth size | member | [-Fine,-]{+"Fine",+} [-Medium-]{+"Medium"+} or [-Coarse,-]{+"Coarse",+} with the module beside it and "At least 12 teeth on this printer"
@ E3 edit
~ Teeth | result | 20 [-and-]{+"and"+} 60, editable
@ E4 edit
~ Place on | pick | [-A-]{+"Flat+} [-face,-]{+face", which a click in the view picks,+} or [-two-]{+"Two+} [-shafts;-]{+shafts", shafts or round holes, the small gear first;+} with two shafts the distance is [-fixed-]{+"fixed by the shafts"+} and shown with a lock
@ E6 edit
~ More | member | [-Module,-]{+Closed+} [-Pressure-]{+at+} [-angle-]{+first: "Module", "Pressure angle", "Backlash"+} and [-Backlash,-]{+"Width",+} each explained in one line on hover; backlash reads "from your printer"{+ until another is typed, and then has "Use the printer's"+}
@ E7 edit
~ Offers | fit result | [-Buttons-]{+A button for each pair that fits instead, with its ratio, teeth and tooth size,+} such as "2.48 : 1 (23 and 57 [-teeth)"-]{+teeth)+} [-and-]{+·+} [-"Coarse-]{+Medium+} [-teeth"-]{+teeth"; a click takes it+}
@ E8 edit
~ Mesh preview | geometry | Both gears drawn meshing, with the contact [-enlarged-]{+enlarged, in the panel; the view shows both outlines where they will stand+}
@ E9 edit
~ Kind | - | Spur by default; Bevel, Worm and Cam open with their own [-fields-]{+fields. Not built yet (#113)+}
@ I1 replace
- entry: Gear ▸ Pair in the Motion tools
+ entry: Gear in the Motion tools of Model, or "Make gears" in Assembly; it opens in Assembly, and OK goes on to the new link, where the teeth are checked and a motor is added. "Change the gears" at the link opens it again for the same gears
@ I2 edit
~ Dragging the pinion in the viewport{+ while the panel is open+} moves it around the large gear at a fixed [-distance-]{+distance; Esc during the drag puts it back+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,6 +7,6 @@
   Titled(title: "camera slider") {
-    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Model", type: "3D print", units: "mm · 0.01", selected: "Carriage · top face", hint: "Drag the pinion around the large gear to choose where the motor goes") tools: {
-      MotionTools(on: "Gear ▾")
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Gear pair", hint: "Drag the small gear round the large one to move it · OK keeps the pair · Esc closes the panel") tools: {
+      AssemblyTools(on: "Make gears")
     } left: {
-      Label("Model tree")
+      Label("Assembly tree")
       TreeWidget {
@@ -38,3 +38,3 @@
         HStack(spacing: 6) { Label("Teeth").frame(width: 66); HStack(spacing: 6) { LineEdit("20").frame(width: 52); Text("and"); LineEdit("60").frame(width: 52) }.id("E3"); Callout(3) }
-        HStack(spacing: 6) { Label("Place on").frame(width: 66); LineEdit("Carriage top face").frame(width: 130).id("E4"); Callout(4) }
+        HStack(spacing: 6) { Label("Place on").frame(width: 66); VStack(alignment: .leading, spacing: 4) { HStack(spacing: 4) { PushButton("Flat face", checked: true); PushButton("Two shafts") }; PushButton("Carriage · flat face") }.id("E4"); Callout(4) }
         HStack(spacing: 6) { Label("Distance").frame(width: 66); Text("40 mm between centres").bold().id("E5"); Callout(5) }
@@ -44,4 +44,5 @@
           HStack(spacing: 6) { Label("Pressure angle").frame(width: 96); LineEdit("20°").frame(width: 60) }
-          HStack(spacing: 6) { Label("Backlash").frame(width: 96); LineEdit("0.15 mm").frame(width: 60) }
+          HStack(spacing: 6) { Label("Backlash").frame(width: 96); LineEdit("0.22 mm").frame(width: 60) }
           Text("from your printer").foregroundStyle(.secondary)
+          HStack(spacing: 6) { Label("Width").frame(width: 96); LineEdit("8 mm").frame(width: 60) }
         }
@@ -58,4 +59,4 @@
     HStack(spacing: 8) { Label("Ratio").frame(width: 66); LineEdit("2.5 : 1").frame(width: 90); Spacer().frame(width: 20); Label("Place on"); LineEdit("Motor shaft, Pan shaft").frame(width: 170) }
-    HStack(spacing: 8) { Label("Distance").frame(width: 66); Image(systemName: "lock.fill"); Text("40 mm between centres").bold() }
-    HStack(spacing: 8) { HStack(spacing: 8) { PushButton("2.48 : 1 (23 and 57 teeth)"); PushButton("2.64 : 1 (22 and 58 teeth)") }.id("E7"); Callout(7) }
+    HStack(spacing: 8) { Label("Distance").frame(width: 66); Image(systemName: "lock.fill"); Text("40 mm between centres").bold(); Text("fixed by the shafts").foregroundStyle(.secondary) }
+    HStack(spacing: 8) { VStack(alignment: .leading, spacing: 4) { PushButton("2.48 : 1 (23 and 57 teeth) · Medium teeth"); PushButton("2.64 : 1 (22 and 58 teeth) · Medium teeth") }.id("E7"); Callout(7) }
     PanelEnd(ready: false)
```
