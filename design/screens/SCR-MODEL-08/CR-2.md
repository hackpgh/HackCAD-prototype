---
id: SCR-MODEL-08.CR-2
target: SCR-MODEL-08
kind: correction
version: 0.12.2
date: 2026-12-18
issue: "#42"
summary: "as built (#42): types in two columns, head sizes only for the types that use them, a Depth list with Insert length, positions counted with X and Y of the last; sketch points, Centred on, a picked slot direction and Pattern from a part are not in the panel yet; OK is off while the ghost is red"
pins: [definition@0.7.0]
from: 0fcc8e6e395a
to: c6feecccde97
---

## Clauses

@ E1 edit
~ Type | Simple, Counterbore, Countersink, Tapped, Heat-set insert, Slot | picture of the section beside [-each.-]{+each, in two columns.+}
@ E2 edit
~ Screw or insert | list of sizes from the [-library-]{+library, the inserts for Heat-set insert+} | fills in the diameters; "Custom" unlocks them.
@ E3 edit
~ Sizes | [-diameter,-]{+diameter+} [-head,-]{+for every type; head for Counterbore and Countersink;+} depth of head {+for Counterbore +}| [-shown-]{+the+} [-for-]{+library's+} [-every-]{+values+} [-type,-]{+in mm,+} editable only with Custom.
@ E4 replace
- Depth | value, or Through | Through is the default for Simple.
+ Depth | a list of Through or Depth, with the depth's value beside Depth; Insert length for a Heat-set insert | Through is the default for Simple, Counterbore, Countersink and Slot, a depth of 10 mm for Tapped, the insert's length for Heat-set insert.
@ E5 replace
- Position | X and Y from the face's origin, sketch points, or "Centred on" a round edge | several positions make one step.
+ Position | how many holes are placed, with a cross that takes them away, and X and Y in mm of the last one, measured from the project's origin as seen on the face; sketch points and "Centred on" a round edge are not in the panel yet | each click on the same flat face adds a position, and several positions make one step; a click on another face starts again there.
@ E7 replace
- Slot | Length (±) and Direction | Slot only.
+ Slot | Length (±), 5 mm by default, and Direction as an angle in degrees from X | Slot only; a line or an edge cannot be picked for the direction yet.
@ E8 edit
~ Pattern from a part | a library part's hole pattern | places all holes of that [-pattern.-]{+pattern; not in the panel yet.+}
@ S2 edit
~ off the face: the ghost is red, "This hole misses the [-part".-]{+part"; OK is off and Enter adds nothing.+}
@ S3 edit
~ too deep for a blind hole:{+ the ghost and the warning are+} amber, "Breaks through the other side"; OK still works.
@ I1 edit
~ entry: H,{+ the toolbar or command search,+} with or without a face [-selected.-]{+selected; the holes are placed by clicking the face.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -21,9 +21,13 @@
       HStack(alignment: .top, spacing: 4) {
-        VStack(alignment: .leading, spacing: 3) {
-          PictureChoice(picture: "SCR-MODEL-08/simple.svg", name: "Simple")
-          PictureChoice(picture: "SCR-MODEL-08/bore.svg", name: "Counterbore")
-          PictureChoice(picture: "SCR-MODEL-08/sink.svg", name: "Countersink")
-          PictureChoice(picture: "SCR-MODEL-08/tapped.svg", name: "Tapped")
-          PictureChoice(picture: "SCR-MODEL-08/insert.svg", name: "Heat-set insert")
-          PictureChoice(picture: "SCR-MODEL-08/slot.svg", name: "Slot", checked: true)
+        HStack(alignment: .top, spacing: 3) {
+          VStack(alignment: .leading, spacing: 3) {
+            PictureChoice(picture: "SCR-MODEL-08/simple.svg", name: "Simple")
+            PictureChoice(picture: "SCR-MODEL-08/sink.svg", name: "Countersink")
+            PictureChoice(picture: "SCR-MODEL-08/insert.svg", name: "Heat-set insert")
+          }
+          VStack(alignment: .leading, spacing: 3) {
+            PictureChoice(picture: "SCR-MODEL-08/bore.svg", name: "Counterbore")
+            PictureChoice(picture: "SCR-MODEL-08/tapped.svg", name: "Tapped")
+            PictureChoice(picture: "SCR-MODEL-08/slot.svg", name: "Slot", checked: true)
+          }
         }
@@ -38,4 +42,2 @@
           FormRow("Diameter:") { LineEdit("3.4 mm").disabled() }
-          FormRow("Head:") { LineEdit("5.5 mm").disabled() }
-          FormRow("Depth of head:") { LineEdit("3 mm").disabled() }
         }
@@ -44,5 +46,6 @@
       }
-      FormLayout { FormRow("Depth:") { ComboBox(items: ["Through", "Value"], currentText: "Through"); Callout(4) }.id("E4") }
+      FormLayout { FormRow("Depth:") { ComboBox(items: ["Through", "Depth"], currentText: "Through"); Callout(4) }.id("E4") }
       HStack(spacing: 6) {
         FormLayout {
+          FormRow("Position:") { Text("1 hole") }
           FormRow("Position X:") { LineEdit("70 mm").state(.focused) }
@@ -56,3 +59,3 @@
           FormRow("Length (±):") { LineEdit("1.5 mm") }
-          FormRow("Direction:") { LineEdit("Along X") }
+          FormRow("Direction:") { LineEdit("0°") }
         }
@@ -61,7 +64,2 @@
       }
-      VStack(alignment: .leading, spacing: 4) {
-        HStack(spacing: 6) { Text("Pattern from a part:"); Callout(8) }
-        LineEdit("NEMA 17 · 4 holes", clearButtonEnabled: true)
-      }
-      .id("E8")
       Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and locked unless Custom is chosen.
+The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and locked unless Custom is chosen. Only the sizes the type uses are shown: a head for Counterbore and Countersink, its depth for Counterbore.
```
