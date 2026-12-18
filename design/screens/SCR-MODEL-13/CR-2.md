---
id: SCR-MODEL-13.CR-2
target: SCR-MODEL-13
kind: revision
version: 0.10.6
date: 2026-12-18
issue: "#30"
summary: "as built (#30): Revolve turns about a line of its sketch or one of the sketch's axes, not an edge; Sweep follows curves of one sketch, not edges, and Follow face starts on a flat face; a loft's matches cannot be moved; the Revolve, Sweep and Loft panels as built (no angle arrow, Follow face or guide curves in the panel, Operation as a list, hints and the loft order line); pictures of the three tools"
pins: [definition@0.5.0]
from: 76b1c0592078
to: 6a8f067f2772
---

## Clauses

@ E1 replace
- Profile | picked region | Loft takes two or more, in order, and they can be reordered in a list.
+ Profile | picked region | Revolve and Sweep show "1 region" or "2 regions" with a cross that picks nothing; Loft takes two or more, each a region of its own sketch, in a list in order (named by the sketch, with "· region 2" when it has several).
@ E2 replace
- Axis | a sketch line or an edge | Revolve only.
+ Axis | a line of the profile's sketch, often its construction line | Revolve only; shows the line's name ("Line 5"); a straight edge of a body cannot be picked yet.
@ E3 replace
- Angle | 360° by default | Revolve only; drag the arrow or type.
+ Angle | 360° by default | Revolve only; typed in a number field from 0.01° to 360° (tooltip "360° makes a whole turn"); the ghost turns as it is typed; no arrow to drag yet.
@ E4 replace
- Path | connected lines, arcs or splines, or edges | Sweep only.
+ Path | connected lines, arcs or splines of one sketch | Sweep only; shows "2 curves" with a cross that picks no path; edges of a body cannot be picked yet.
@ E5 edit
~ Profile along the path | {+the words "Profile along the path" above the choices +}Follow the [-path,-]{+path+} [-or-]{+(checked) and+} Keep upright | Sweep only.
@ E6 edit
~ Follow face | switch with a face picker | Sweep only; keeps the profile on a curved [-face.-]{+face; not in the panel yet (the project file and the core have it).+}
@ E7 edit
~ Circle Ø | quick round profile without a [-sketch-]{+sketch, 10 mm by default+} | Sweep [-only.-]{+only; shown while no region is picked, when Profile reads "Circle (or click a region)".+}
@ E8 replace
- Guide curves | optional | Loft only.
+ Guide curves | optional | Loft only; not in the panel yet (the project file and the core have them).
@ E9 edit
~ Operation |{+ a list of+} New body, Join, Cut, Intersect | as for Extrude.
@ S1 replace
- missing input: the hint bar asks for the next pick ("Now click the axis").
+ missing input: the hint bar asks for the next pick: "Click a closed region to turn" and "Now click the axis" (Revolve), "Click a closed region, or click the path for a round profile" and "Now click the path" (Sweep), "Click a closed region: the first profile" and "Now click the next profile" (Loft); then "Enter adds the step · Esc cancels", for Sweep and Loft "Click more to add them · Enter adds the step · Esc cancels".
@ S2 replace
- profile crosses the axis: red ghost, "The profile crosses the axis".
+ profile crosses the axis: the ghost, thin lines of the profile turned through the angle, is drawn red, and the hint bar and the panel say "The profile crosses the axis"; Enter adds nothing.
@ S3 edit
~ path too tight: red at the bend, "The path bends more tightly than the profile [-allows".-]{+allows"; as built only the panel says why the step could not be built, and the step is taken back.+}
@ S4 replace
- loft profiles twisted: lines between matching points are shown and can be dragged.
+ loft profiles out of order: a thin line through the middles of the profiles, in order, is drawn, red when it turns back on itself, and the hint bar says "The profiles are out of order · Alt+Up and Alt+Down in the list move them"; matching points are not shown and cannot be dragged yet.
@ S5 insert after S4
+ added: the panel closes, the new body is selected and "Revolve 1 added" is announced; a step the core cannot build is taken back and the panel says why.
@ I1 edit
~ entry: R for Revolve outside a sketch; Sweep and Loft on the toolbar [-or-]{+of a machining project, and+} in the [-search.-]{+search and More elsewhere.+}
@ A1 edit
~ the picks are listed in text, so that the order of loft profiles can be changed without the [-pointer.-]{+pointer: Alt+Up and Alt+Down move the chosen profile in the list.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,8 +22,7 @@
       FormLayout {
-        FormRow("Profile:") { LineEdit("Circle Ø2"); Callout(1) }.id("E1")
-        FormRow("Circle Ø:") { LineEdit("2 mm").state(.focused); Callout(7) }.id("E7")
-        FormRow("Path:") { LineEdit("Spline: swoosh", clearButtonEnabled: true); Callout(4) }.id("E4")
+        FormRow("Profile") { LineEdit("Circle (or click a region)", clearButtonEnabled: true); Callout(1) }.id("E1")
+        FormRow("Path") { LineEdit("1 curve", clearButtonEnabled: true); Callout(4) }.id("E4")
       }
       VStack(alignment: .leading, spacing: 5) {
-        HStack(spacing: 6) { Text("Profile along the path:"); Callout(5) }
+        HStack(spacing: 6) { Text("Profile along the path"); Callout(5) }
         RadioButton("Follow the path", checked: true); RadioButton("Keep upright")
@@ -31,12 +30,6 @@
       .id("E5")
-      VStack(alignment: .leading, spacing: 5) {
-        HStack(spacing: 6) { Toggle("Follow face", isOn: true); Callout(6) }
-        LineEdit("Outer · 3 faces", clearButtonEnabled: true)
+      FormLayout {
+        FormRow("Circle Ø") { LineEdit("2 mm").state(.focused); Callout(7) }.id("E7")
+        FormRow("Operation") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "Join"); Callout(9) }.id("E9")
       }
-      .id("E6")
-      VStack(alignment: .leading, spacing: 5) {
-        HStack(spacing: 6) { Text("Operation:"); Callout(9) }
-        SegmentedControl(items: ["New body", "Join", "Cut", "Intersect"], selection: "Join")
-      }
-      .id("E9")
       Spacer()
@@ -56,8 +49,7 @@
         FormLayout {
-          FormRow("Profile:") { LineEdit("1 region") }
-          FormRow("Axis:") { LineEdit("Centre line", clearButtonEnabled: true); Callout(2) }.id("E2")
-          FormRow("Angle:") { LineEdit("360°").state(.focused); Callout(3) }.id("E3")
+          FormRow("Profile") { LineEdit("1 region", clearButtonEnabled: true) }
+          FormRow("Axis") { LineEdit("Centre line"); Callout(2) }.id("E2")
+          FormRow("Angle") { LineEdit("360.00°").state(.focused); Callout(3) }.id("E3")
+          FormRow("Operation") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "Intersect") }
         }
-        Text("Operation:")
-        SegmentedControl(items: ["New body", "Join", "Cut", "Intersect"], selection: "Intersect")
         OkCancel()
@@ -72,7 +64,6 @@
         Label("Loft").bold()
-        Text("Profile:")
-        ListWidget { ListWidgetItem("1  Sketch 2 · circle").selected(); ListWidgetItem("2  Sketch 1 · square") }
-        FormLayout { FormRow("Guide curves:") { LineEdit("None"); Callout(8) }.id("E8") }
-        Text("Operation:")
-        SegmentedControl(items: ["New body", "Join", "Cut", "Intersect"], selection: "New body")
+        FormLayout {
+          FormRow("Profiles") { ListWidget { ListWidgetItem("Sketch 2").selected(); ListWidgetItem("Sketch 1") } }
+          FormRow("Operation") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "New body") }
+        }
         OkCancel()
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Three tools with one layout: a profile, and what guides it.
+
+As built (#30), the panels are the plain form of the Extrude properties: one row per pick, with a cross that clears it, the Operation as a list, and the picks listed in words so that a member can follow them without the view. Picking an edge of a body (E2, E4), the angle arrow (E3), Follow face (E6), guide curves (E8), the red bend of a sweep (S3) and dragging the matching points of a loft (S4) are not built yet; the core has Follow face and guide curves.
```
