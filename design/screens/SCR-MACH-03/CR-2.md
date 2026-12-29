---
id: SCR-MACH-03.CR-2
target: SCR-MACH-03
kind: correction
version: pending
date: 2026-12-28
issue: 86
summary: "as built (#86): the type names of the Hole tool, sizes with units and drill names, the button for a through hole and the Hole wizard button"
pins: [definition@0.12.3]
from: 18540b29013b
to: fd7a4f6ba8b8
---

## Clauses

@ E1 edit
~ Type | — | [-"Clearance",-]{+"Simple" (a clearance hole),+} "Tapped", [-"Counterbored",-]{+"Counterbore",+} [-"Countersunk"-]{+"Countersink"+} as pictures in [-section-]{+section, among the types of SCR-MODEL-08+}
@ E2 edit
~ Standard | — | "Metric", "UNC", "UNF"; the project's units choose the [-first-]{+first; hidden for an insert+}
@ E3 edit
~ Size | thread table | "M5 × 0.8", "#10-24", [-"1/4-20"-]{+"1/4-20", and Custom for a hole without a screw+}
@ E4 edit
~ Depth | — | "Through" or a [-thread-]{+depth; for a tapped hole the+} depth{+ of the thread+}
@ E5 edit
~ Result | — | "Tap drill 4.2 mm, 12.4 {+mm +}deep" or "Hole [-5.5,-]{+5.5 mm,+} head [-10"-]{+10 mm, 5 mm deep"; the share of thread and the standard it is from show on hover+}
@ E6 replace
- Closeness | clearance holes | "Close", "Normal", "Loose" with the diameter
+ Closeness | clearance holes | "Close · Ø5.3 mm", "Normal · Ø5.5 mm", "Loose · Ø5.8 mm"; in inches with the drill's name, "Normal · #2 (0.221 in)"
@ S1 edit
~ state too deep: the drill {+with its point +}would leave the [-part-]{+part, or less than 1 mm of it+} → amber, "The drill comes out the other [-side-]{+side."+} [-·-]{+or+} [-Make-]{+"The drill leaves less than 1 mm below it.", with the button "Make+} it a through [-hole?"-]{+hole"; OK still works+}
@ S2 edit
~ state own size: a value was typed over → "own [-size",-]{+size · standard 10 mm" below the sizes,+} with "Back to standard"
@ I1 replace
- entry: H, or "Hole"; the screw sizes follow the plain hole's fields
+ entry: H, "Hole", or "Hole wizard" of a machining project, which opens the same panel with Tapped chosen

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -24,6 +24,6 @@
     LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 6) {
-      PictureButton(picture: "SCR-MACH-03/clearance.svg", name: "Clearance", w: 110, h: 62, width: 124)
+      PictureButton(picture: "SCR-MACH-03/clearance.svg", name: "Simple", w: 110, h: 62, width: 124)
       PictureButton(picture: "SCR-MACH-03/tapped.svg", name: "Tapped", w: 110, h: 62, width: 124)
-      PictureButton(picture: "SCR-MACH-03/counterbored.svg", name: "Counterbored", w: 110, h: 62, width: 124, selected: true)
-      PictureButton(picture: "SCR-MACH-03/countersunk.svg", name: "Countersunk", w: 110, h: 62, width: 124)
+      PictureButton(picture: "SCR-MACH-03/counterbored.svg", name: "Counterbore", w: 110, h: 62, width: 124, selected: true)
+      PictureButton(picture: "SCR-MACH-03/countersunk.svg", name: "Countersink", w: 110, h: 62, width: 124)
     }
@@ -36,5 +36,5 @@
     HStack(spacing: 8) { Head(title: "Closeness"); Callout(6) }
-    VStack(alignment: .leading, spacing: 5) { RadioButton("Close  ·  Ø5.3"); RadioButton("Normal  ·  Ø5.5", checked: true); RadioButton("Loose  ·  Ø5.8") }.id("E6")
+    VStack(alignment: .leading, spacing: 5) { RadioButton("Close · Ø5.3 mm"); RadioButton("Normal · Ø5.5 mm", checked: true); RadioButton("Loose · Ø5.8 mm") }.id("E6")
     HStack(spacing: 8) { Head(title: "Result"); Callout(5) }
-    Text("Hole 5.5, head 10").id("E5")
+    Text("Hole 5.5 mm, head 10 mm, 5 mm deep").id("E5")
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Adds the wall charts to the hole tool; placing and patterning holes stay as they are for every project type.
+Adds the wall charts to the hole tool; placing and patterning holes stay as they are for every project type, and so do the sizes, the slot and the inserts of SCR-MODEL-08, which is the same panel.
```
