---
id: SCR-CAM-02.CR-5
target: SCR-CAM-02
kind: correction
version: pending
date: 2026-12-30
issue: "#92"
summary: "as built (#92): one operation for each step of the history, an outline that waits for the other side, the published or typed depth of a pass, own offsets in place of Clipper2, fewer tabs where four do not fit, and the controls of the panel and the setup list"
pins: [definition@0.12.4]
from: 8334456a127a
to: 829806abc1d4
---

## Clauses

@ E2 edit
~ What the cut asks and its depth | operation | The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width. [-They-]{+For a pocket and a contour Use selection takes the faces that+} are [-typed;-]{+selected+} [-from-]{+in+} the [-issues-]{+view,+} [-of-]{+a line says how many shapes+} the [-toolpaths-]{+cut+} [-on-]{+has,+} [-they-]{+and the sizes+} come from the [-model, shown in purple if from a parameter,-]{+model;+} a typed value [-replacing-]{+replaces+} the model's for this [-operation-]{+operation,+} [-with-]{+and+} Reset to model{+ gives it back. A contour also has its side (Outside, Inside, On the line), a pocket its stepover. For the other kinds the sizes are typed until they have toolpaths (#93)+}
@ E7 edit
~ Tabs | contour only | On, number, width and height; {+the app spaces them evenly and out of the corners. Without +}tabs [-can-]{+a+} [-be-]{+line+} [-dragged-]{+says that the part comes loose. Dragging them+} along the [-outline.-]{+outline+} [-Not-]{+is not+} built[- yet (#92)-]
@ E8 edit
~ Cannot reach | geometry and bit | Amber line and marks in the viewport where the bit does not fit, with {+the narrowest width, and +}Use a smaller [-bit.-]{+bit,+} [-Not-]{+which+} [-built-]{+looks+} [-yet-]{+for+} [-(#92)-]{+one that gets in+}
@ S1 edit
~ state ready: a bit is chosen and the path is made → path [-drawn-]{+drawn, and depth, number of layers+} and time for this operation [-shown; the path comes with #92-]{+shown+}
@ I1 edit
~ entry: Plan a cut, or an operation of the setup list opened by double-click, Enter or its menu; [-from-]{+Pocket+} [-#92-]{+or+} [-on also a tool-]{+Contour+} of the [-toolbar-]{+toolbar,+} with [-geometry-]{+what is+} selected{+ in the view+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,2 +22,4 @@
       FormLayout {
+        FormRow("") { Text("Cuts 1 shape(s) of the model.") }
+        FormRow("") { PushButton("Use selection") }
         FormRow("Narrowest place") { LineEdit("3/4") }
@@ -25,2 +27,3 @@
         FormRow("Depth") { LineEdit("3/8") }
+        FormRow("Stepover") { LineEdit("40 %") }
       }
@@ -82,3 +85,3 @@
     .padding(8).frame(width: 290).border(.separator)
-    StateCaption(text: "With the toolpaths (#92):")
+    StateCaption(text: "For a contour, and for a bit that does not get in everywhere:")
     VStack(alignment: .leading, spacing: 10) {
@@ -86,7 +89,8 @@
         VStack(alignment: .leading, spacing: 6) {
+          FormLayout { FormRow("Side") { ComboBox(items: ["Outside", "Inside", "On the line"], currentText: "Outside") } }
           CheckBox("Tabs", checked: true)
           FormLayout {
-            FormRow("Number:") { SpinBox(value: 6) }
-            FormRow("Width:") { LineEdit("1/2 in") }
-            FormRow("Height:") { LineEdit("1/8 in") }
+            FormRow("Number of tabs") { SpinBox(value: 4) }
+            FormRow("Tab width") { LineEdit("1/4") }
+            FormRow("Tab height") { LineEdit("3/32") }
           }
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
-**As built (#91).** A cut is planned before the app can make a toolpath: a member chooses the kind of cut, types what the bit has to do and gets a bit with a reason, or is told what a different bit changes. The numbers stand below the presets all the time, because a bit breaks through a number that nobody looked at. They come from the makers' published data; the app says so, and that nobody has cut with them here and nobody has measured the machine. What the shapes of the model give later (E2), the tabs, the check whether the bit reaches every corner and the drawn path come with #92 and #93.
+**As built (#91).** A cut is planned before the app can make a toolpath: a member chooses the kind of cut, types what the bit has to do and gets a bit with a reason, or is told what a different bit changes. The numbers stand below the presets all the time, because a bit breaks through a number that nobody looked at. They come from the makers' published data; the app says so, and that nobody has cut with them here and nobody has measured the machine.
+
+**As built (#92).** A pocket and a contour take their sizes from the shape of the part, so that nobody types a depth that the model knows. The path is drawn once the cut is added, and is worked out beside the window; the panel says how deep, in how many layers and how long, and where the bit does not get in. Only flat bits make a path. Sizes that come from a parameter are not marked in purple.
```
