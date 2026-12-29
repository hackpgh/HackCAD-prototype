---
id: SCR-MODEL-08.CR-5
target: SCR-MODEL-08
kind: correction
version: pending
date: 2026-12-28
issue: 86
summary: "as built (#86): types in the order of the panel, a screw's sizes can be typed over, standard, closeness and result above and below the sizes"
pins: [definition@0.12.3]
from: d6017ad026d2
to: 9903d7797dbf
---

## Clauses

@ E1 edit
~ Type | Simple, Counterbore, {+Tapped, +}Countersink, [-Tapped,-]{+Slot,+} Heat-set [-insert, Slot-]{+insert+} | picture of the section beside each, in two columns.
@ E2 edit
~ Screw or insert | list of sizes from the library, the inserts for Heat-set insert | fills in the diameters; "Custom" [-unlocks-]{+is+} [-them.-]{+for a hole without a screw. The standard above it and the closeness below it are those of SCR-MACH-03.+}
@ E3 edit
~ Sizes | diameter for every type; head for Counterbore and Countersink; depth of head for Counterbore | the library's values in [-mm,-]{+the+} [-editable-]{+project's+} [-only-]{+units;+} [-with-]{+a+} [-Custom.-]{+screw's can be typed over and are then marked as the member's own (SCR-MACH-03), an insert's cannot.+}
@ S3 edit
~ too deep for a blind hole: the ghost and the warning are amber, "Breaks through the other side"; OK still works.{+ A tapped hole has the warning of SCR-MACH-03 instead.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -24,4 +24,4 @@
             PictureChoice(picture: "SCR-MODEL-08/simple.svg", name: "Simple")
-            PictureChoice(picture: "SCR-MODEL-08/sink.svg", name: "Countersink")
-            PictureChoice(picture: "SCR-MODEL-08/insert.svg", name: "Heat-set insert")
+            PictureChoice(picture: "SCR-MODEL-08/tapped.svg", name: "Tapped")
+            PictureChoice(picture: "SCR-MODEL-08/slot.svg", name: "Slot", checked: true)
           }
@@ -29,4 +29,4 @@
             PictureChoice(picture: "SCR-MODEL-08/bore.svg", name: "Counterbore")
-            PictureChoice(picture: "SCR-MODEL-08/tapped.svg", name: "Tapped")
-            PictureChoice(picture: "SCR-MODEL-08/slot.svg", name: "Slot", checked: true)
+            PictureChoice(picture: "SCR-MODEL-08/sink.svg", name: "Countersink")
+            PictureChoice(picture: "SCR-MODEL-08/insert.svg", name: "Heat-set insert")
           }
@@ -37,3 +37,4 @@
       FormLayout {
-        FormRow("Screw:") { ComboBox(items: ["M3", "M4", "M5", "Custom"], currentText: "M3", editable: true); Callout(2) }.id("E2")
+        FormRow("Standard:") { ComboBox(items: ["Metric", "UNC", "UNF"], currentText: "Metric") }
+        FormRow("Screw:") { ComboBox(items: ["M3 × 0.5", "M4 × 0.7", "M5 × 0.8", "Custom"], currentText: "M3 × 0.5", editable: true); Callout(2) }.id("E2")
       }
@@ -41,3 +42,3 @@
         FormLayout {
-          FormRow("Diameter:") { LineEdit("3.4 mm").disabled() }
+          FormRow("Diameter:") { LineEdit("3.4 mm") }
         }
@@ -64,2 +65,6 @@
       }
+      FormLayout {
+        FormRow("Closeness:") { VStack(alignment: .leading, spacing: 3) { RadioButton("Close · Ø3.2 mm"); RadioButton("Normal · Ø3.4 mm", checked: true); RadioButton("Loose · Ø3.6 mm") } }
+        FormRow("Result:") { Text("Hole 3.4 mm") }
+      }
       Spacer()
@@ -78,3 +83,3 @@
         FormRow("Type:") { ComboBox(items: ["Tapped"], currentText: "Tapped") }
-        FormRow("Screw:") { ComboBox(items: ["M5"], currentText: "M5") }
+        FormRow("Screw:") { ComboBox(items: ["M5 × 0.8"], currentText: "M5 × 0.8") }
         FormRow("Depth:") { LineEdit("10 mm") }
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and locked unless Custom is chosen. Only the sizes the type uses are shown: a head for Counterbore and Countersink, its depth for Counterbore.
+The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and a screw's can be typed over; those of an insert are locked. The threads and screw standards are described in SCR-MACH-03; both screens are one panel. Only the sizes the type uses are shown: a head for Counterbore and Countersink, its depth for Counterbore.
```
