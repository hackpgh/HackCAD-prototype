---
id: SCR-MODEL-15.CR-2
target: SCR-MODEL-15
kind: revision
version: 0.16.14
date: 2026-12-22
issue: "#136"
summary: "as built (#136): one Print features tool with a Make choice; snap fit gains Thickness and a shared Clearance row; hinge gap measured with a material note; spring gains Pressed and Show; Test fit opens the Fit tool; diffuser, S4 and dragging not built; snap strain is a step value; spring default turns and travel"
pins: [definition@0.11.1]
from: e7fb541dddfa
to: 4c342b0b1990
---

## Clauses

@ E1 edit
~ Snap fit | Body with hook, Body with catch, Number, Width, {+Thickness, +}Overlap,{+ then the shared+} Clearance {+row +}|{+ the+} hooks are [-placed-]{+spread evenly+} along the [-shared -]edge [-and-]{+the+} [-can-]{+bodies+} [-be-]{+share;+} [-dragged.-]{+dragging them is not built yet (I2).+}
@ E2 edit
~ Living hinge | Body 1, Body 2, Thickness, [-Gap-]{+Gap, and the note "PETG, PP or TPU last longer in a hinge than PLA."+} | the strip spans the edge the bodies [-share.-]{+share; Gap is measured between the bodies and read-only: moving a body changes it.+}
@ E3 edit
~ Spring | Moving body, Fixed body, Type "Zigzag flexure", Turns, Travel, {+Pressed (the direction), Show (Released or Compressed), then the shared +}Clearance{+ row+} | [-shown-]{+Show+} [-compressed-]{+draws+} [-and-]{+the+} [-released.-]{+spring as printed or pressed by the whole travel.+}
@ E4 edit
~ Diffuser | Opening edge, Thickness, Inset, Material | makes a new translucent [-body.-]{+body; not built yet.+}
@ E6 replace
- Test fit | button beside Clearance | as in SCR-MODEL-09.
+ Test fit | button beside Clearance, in one Clearance row shared by Snap fit and Spring | opens the Fit tool (SCR-MODEL-09) on the first body.
@ S4 edit
~ opening not closed: "Pick the edge of a closed [-opening".-]{+opening"; not built yet, with the diffuser.+}
@ I1 replace
- entry: the Print features group on the toolbar.
+ entry: one Print features tool on the 3D-print toolbar; its Make choice picks Snap fit, Living hinge or Spring.
@ I2 edit
~ dragging in the viewport moves hooks or the spring along the [-edge.-]{+edge; not built yet.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,3 +7,3 @@
   AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "2 bodies selected", hint: "Body shown with the spring behind the front wall") tools: {
-    PrintTools(active: "Print features ▾")
+    PrintTools(active: "Print features")
   } left: {
@@ -26,2 +26,4 @@
           FormRow("Travel:") { LineEdit("=lever_travel") }
+          FormRow("Pressed:") { ComboBox(items: ["Down (−Z)"], currentText: "Down (−Z)") }
+          FormRow("Show:") { ComboBox(items: ["Released", "Compressed"], currentText: "Released") }
         }
@@ -53,2 +55,3 @@
         FormRow("Width:") { LineEdit("8 mm") }
+        FormRow("Thickness:") { LineEdit("1.6 mm") }
         FormRow("Overlap:") { LineEdit("0.6 mm") }
@@ -67,3 +70,3 @@
         FormRow("Thickness:") { LineEdit("0.4 mm") }
-        FormRow("Gap:") { LineEdit("2 mm") }
+        FormRow("Gap:") { Label("2 mm") }
       }
@@ -72,2 +75,3 @@
     }
+    Text("PETG, PP or TPU last longer in a hinge than PLA.").font(.caption).foregroundStyle(.secondary)
   }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,6 @@
 Four small mechanisms with one layout: what is joined, how it moves, and the gap.
+
+As built (#136): one Print features tool on the 3D-print toolbar holds the three kinds that are built (snap fit, living
+hinge, spring) behind a Make choice; the diffuser (E4, S4) and dragging hooks or a spring in the viewport (I2) are not
+built yet. A living hinge whose gap is less than 3.2 times its thickness fails with "The gap must be at least … mm for the
+hinge to fold shut."
```
