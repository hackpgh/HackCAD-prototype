---
id: SCR-MODEL-14.CR-2
target: SCR-MODEL-14
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): the panel for text, drawings and scales on a face"
pins: [definition@0.12.3]
from: 6d7344bc5e4d
to: 6525a25efda4
---

## Clauses

@ E1 edit
~ Source | Text, a drawing file, a sketch, or a scale | a {+list; a +}file can{+ also+} be dropped on a face.
@ E3 edit
~ Width | value; the height follows | drawing files only; starts at the size stored in the [-file.-]{+file; for a file without units the panel asks to check it.+}
@ E4 edit
~ Result | [-Emboss-]{+"Emboss+} [-(raise)-]{+(raise)"+} or [-Engrave-]{+"Engrave+} [-(sink)-]{+(sink)"+} | with Height or [-Depth.-]{+Depth; Text begins raised, Engrave begins sunk.+}
@ E5 edit
~ Position | [-centred-]{+two+} [-on-]{+numbers, right and up from the middle of+} the face, or dragged; angle | snaps to the middle of the [-face.-]{+face; a button puts it back there; from the zero point for a scale that has one.+}
@ E6 edit
~ Scale | Length, Tick every, Number every, Zero point, Direction | scales [-only.-]{+only; Zero point is a round edge that was clicked, or the middle of the face.+}
@ E9 edit
~ File report | after a drop | "14 closed outlines · 2 open", with Show {+for the loose ends +}and{+ the tick box+} "Close gaps under 0.01 [-mm".-]{+mm"; texts in the file are left out and counted.+}
@ E10 insert after E9
+ Rules apart | the distance between the two rules | Fence scale only; at first as far as the face allows, 24 in at most.
@ E11 insert after E10
+ Through | tick box, off by default | engraving only; without it a depth that goes through the part is refused.
@ E12 insert after E11
+ Thinnest line | the width of the bit or line that the member will use | empty means the nozzle of the chosen printer.
@ S2 replace
- file cannot be read: "This file has no outlines HackCAD can use", with the reason.
+ file cannot be read: the name of the file and the reason, such as "This file has no outlines, only text. Turn the text into paths in the program that made it."
@ S3 edit
~ lettering too fine for the printer or bit: amber, [-"Lines-]{+"The thinnest line is 0.321 mm: lines+} thinner than 0.4 mm may not [-print".-]{+print."; only when a printer is chosen; with a width in E12 it ends "are too thin for this bit." instead.+}
@ S4 edit
~ runs over the edge: amber outline, "Runs over the edge of the [-face".-]{+face."; OK stays on.+}
@ S5 insert after S4
+ missing font or character: "This computer doesn't have Futura. If you change the words, Inter Bold is used instead."; the outlines stay as they are until then; a character the font lacks is named and comes from the built-in font.
@ I1 edit
~ entry: Text [-or-]{+on the toolbar of Woodworking and 3D print,+} Engrave on [-the-]{+that+} [-toolbar,-]{+of Woodworking,+} or dropping a [-file.-]{+file on a face.+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -8,4 +8,5 @@
     ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole")
+    ToolButton("Pattern"); ToolButton("Turning profile")
     ToolButton("Engrave", checked: true)
-    ToolButton("Pattern"); ToolButton("Insert part")
+    ToolButton("Inlay"); ToolButton("Text")
   } left: {
@@ -24,3 +25,3 @@
         FormRow("Source:") { ComboBox(items: ["Text", "Drawing file", "Sketch", "Scale"], currentText: "Scale"); Callout(1) }.id("E1")
-        FormRow("Preset:") { ComboBox(items: ["Fence scale"], currentText: "Fence scale"); Callout(7) }.id("E7")
+        FormRow("Preset:") { ComboBox(items: ["None", "Fence scale"], currentText: "Fence scale"); Callout(7) }.id("E7")
       }
@@ -38,2 +39,3 @@
       HBoxLayout(spacing: 6) { CheckBox("Left-right rule").id("E8"); Callout(8); Spacer() }
+      FormLayout { FormRow("Rules apart:") { LineEdit("24 in"); Callout(10) }.id("E10") }
       HStack(spacing: 6) {
@@ -47,5 +49,7 @@
       }
+      HBoxLayout(spacing: 6) { CheckBox("Through").id("E11"); Callout(11); Spacer() }
+      FormLayout { FormRow("Thinnest line:") { LineEdit("0.4 mm"); Callout(12) }.id("E12") }
       HStack(spacing: 6) {
         FormLayout {
-          FormRow("Position:") { LineEdit("On the bit opening") }
+          FormRow("Position:") { LineEdit("0 in"); LineEdit("0 in"); PushButton("Middle") }
           FormRow("Angle:") { LineEdit("0°") }
@@ -89,3 +93,3 @@
           HStack(spacing: 6) { Text("14 closed outlines · 2 open"); PushButton("Show"); Callout(9) }
-          PushButton("Close gaps under 0.01 mm")
+          CheckBox("Close gaps under 0.01 mm")
         }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One tool puts lettering, drawings and rulers on a face. The fence scale is ready-made, because members set the direction wrong when they built it themselves.
+
+As built (#80) the panel shows only the rows that belong to the source. While a finished step is changed there is no ghost: OK shows the result. On a curved face the artwork cannot be dragged; another click moves it.
```
