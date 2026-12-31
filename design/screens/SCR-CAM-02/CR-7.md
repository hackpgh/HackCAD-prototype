---
id: SCR-CAM-02.CR-7
target: SCR-CAM-02
kind: correction
version: pending
date: 2026-12-30
issue: "#423"
summary: "as built (#423): the depth of a cut counts from the top of the blank, shown and typed, and a line below it says so"
pins: [definition@0.12.4]
from: 51840803d0a3
to: 843461b4297f
---

## Clauses

@ E2 edit
~ What the cut asks and its depth | operation | The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width. Use selection takes the faces that are selected in the view, a line says how many shapes the cut has, and the sizes come from the model; a typed value replaces the model's for this operation, and Reset to model gives it back.{+ The depth, shown and typed, counts from the top of the blank as it lies on the machine; a line below it says so and, where the part begins lower, by how much and how deep the cut is in the part, such as "Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part."; it also says when the bit goes on below the blank, and that a V-carve goes less deep where the shape is narrow. The depth of a countersink and of engraved lines follows from their width and the angle of the bit and is only to be read.+} A contour also has its side (Outside, Inside, On the line), a pocket and a facing their stepover, a facing also its number of passes, and a drilled, bored or tapped hole how far the bit goes on below the blank where the hole goes through. A drill of another size than the hole is named with the difference, such as "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.", and makes no path until "Use this drill all the same" is ticked; another bit takes the tick away
@ S1 edit
~ state ready: a bit is chosen and the path is made → path drawn, and [-depth,-]{+depth from the top of the blank,+} number of layers and time for this operation shown

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -26,3 +26,4 @@
         FormRow("Inside corner") { LineEdit("") }
-        FormRow("Depth") { LineEdit("3/8") }
+        FormRow("Depth") { LineEdit("5/8") }
+        FormRow("") { Text("Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part.").foregroundStyle(.secondary) }
         FormRow("Stepover") { LineEdit("40 %") }
@@ -44,3 +45,3 @@
     }
-    HStack(alignment: .top, spacing: 6) { Text("It is the largest bit that fits the narrowest place, 3/4 in wide, and it reaches the depth of 3/8 in; upcut flutes lift the chips out.").frame(maxWidth: .infinity, alignment: .leading).id("E4"); Callout(4) }
+    HStack(alignment: .top, spacing: 6) { Text("It is the largest bit that fits the narrowest place, 3/4 in wide, and it reaches the depth of 5/8 in; upcut flutes lift the chips out.").frame(maxWidth: .infinity, alignment: .leading).id("E4"); Callout(4) }
     HStack(alignment: .top, spacing: 6) {
@@ -53,3 +54,3 @@
           FormRow("Depth per pass") { LineEdit("1/4") }
-          FormRow("") { Text("2 passes").foregroundStyle(.secondary) }
+          FormRow("") { Text("3 passes").foregroundStyle(.secondary) }
           FormRow("Chip load") { Text("0.0012 in") }
@@ -92,2 +93,3 @@
         FormRow("Depth") { LineEdit("25/32") }
+        FormRow("") { Text("Counted from the top of the blank as it lies on the machine. The bit goes 1/32 in out below the blank.").foregroundStyle(.secondary) }
         FormRow("Below the blank") { LineEdit("1/32") }
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **As built (#93).** Every cut from the top takes its sizes from the model. A cut that cannot be made safely has no path, and the reason stands in the panel: a bit that cannot cut downwards where it would have to, a hole deeper than the bit cuts, a hole for a tap that nothing has drilled before. What can be made but not quite as drawn is made with an amber line, such as a V-carve with a spot narrower than the tip. A drill of another size can be saved, and has no path until the member accepts the difference.
+
+**As built (#423).** The depth has one starting place, the top of the blank as it lies on the machine, and the panel names it below the number. A member can put a caliper or the touch plate there before anything is cut. The line also tells how deep the cut is in the part, because that is the number on the drawing. Before, the panel showed the depth from the top of the blank and took a typed one from the top of the part, so typing the shown number gave a deeper cut when the blank was thicker.
```
