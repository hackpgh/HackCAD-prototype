---
id: SCR-CAM-02.CR-6
target: SCR-CAM-02
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): every cut from the top takes its sizes from the model, a drill of another size makes no path until the member accepts it, and the library knows the tip of a V-bit and the pitch of a tap"
pins: [definition@0.12.4]
from: 829806abc1d4
to: 51840803d0a3
---

## Clauses

@ E2 edit
~ What the cut asks and its depth | operation | The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width.[- For a pocket and a contour-] Use selection takes the faces that are selected in the view, a line says how many shapes the cut has, and the sizes come from the model; a typed value replaces the model's for this operation, and Reset to model gives it back. A contour also has its side (Outside, Inside, On the line), a pocket {+and a facing their stepover, a facing also +}its [-stepover.-]{+number+} [-For-]{+of passes, and a drilled, bored or tapped hole how far+} the [-other-]{+bit+} [-kinds-]{+goes on below+} the [-sizes-]{+blank+} [-are-]{+where+} [-typed-]{+the hole goes through. A drill of another size than the hole is named with the difference, such as "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.", and makes no path+} until [-they-]{+"Use+} [-have-]{+this+} [-toolpaths-]{+drill+} [-(#93)-]{+all the same" is ticked; another bit takes the tick away+}
@ E5 edit
~ How fast | presets, bit, material and machine | "Gentle", "Normal" and "Fast", and below them always shown and editable: spindle speed, feed, plunge feed and depth per [-pass,-]{+pass (for a tap the feed follows from its pitch and the spindle speed),+} with the number of passes and the chip load; "Normal" takes the chip load of the bit for the material, "Gentle" 0.7 times and "Fast" 1.25 times it; a feed above the published one says so below it, such as "Fast: 25 % above the published feed, which is 100.1 in/min at this spindle speed."; a value held back says "Limited by the machine" and which; a number that nobody published is asked for; below them where the numbers come from, and that nobody has cut with them yet
@ E6 edit
~ Missing bit card | recommendation | "No 82° countersink at least 0.385 in wide in the space library.", for each bit that could stand in its effect, such as "A 90° V-bit leaves the screw head about 0.01 in proud.", with "Use 90° V-bit · Safe choice", {+"Choose from the library", where any bit can be taken, +}and "Add bit"
@ I1 edit
~ entry: Plan a cut, or an operation of the setup list opened by double-click, Enter or its menu; [-Pocket-]{+a+} [-or Contour-]{+cut+} of the toolbar, with what is selected in the view

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -78,2 +78,3 @@
           PushButton("Use 90° V-bit · Safe choice")
+          PushButton("Choose from the library")
           PushButton("Add bit")
@@ -83,2 +84,14 @@
       }
+    }
+    .padding(8).frame(width: 290).border(.separator)
+    StateCaption(text: "When the drill has another size than the hole:")
+    VStack(alignment: .leading, spacing: 10) {
+      Text("Drill").bold()
+      FormLayout {
+        FormRow("Hole") { LineEdit("0.236") }
+        FormRow("Depth") { LineEdit("25/32") }
+        FormRow("Below the blank") { LineEdit("1/32") }
+      }
+      AmberLine(text: "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.")
+      CheckBox("Use this drill all the same")
     }
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
-**As built (#92).** A pocket and a contour take their sizes from the shape of the part, so that nobody types a depth that the model knows. The path is drawn once the cut is added, and is worked out beside the window; the panel says how deep, in how many layers and how long, and where the bit does not get in. Only flat bits make a path. Sizes that come from a parameter are not marked in purple.
+**As built (#92).** A pocket and a contour take their sizes from the shape of the part, so that nobody types a depth that the model knows. The path is drawn once the cut is added, and is worked out beside the window; the panel says how deep, in how many layers and how long, and where the bit does not get in. Sizes that come from a parameter are not marked in purple.
+
+**As built (#93).** Every cut from the top takes its sizes from the model. A cut that cannot be made safely has no path, and the reason stands in the panel: a bit that cannot cut downwards where it would have to, a hole deeper than the bit cuts, a hole for a tap that nothing has drilled before. What can be made but not quite as drawn is made with an amber line, such as a V-carve with a spot narrower than the tip. A drill of another size can be saved, and has no path until the member accepts the difference.
```
