---
id: DLG-CAM-01.CR-2
target: DLG-CAM-01
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
pins: [definition@0.12.3]
from: d4997aad47ed
to: b734c4dd9848
---

## Clauses

@ E1 edit
~ Machine | profiles, space library first | Drop-down with "Ready" or "Not ready: travel missing" beside each [-name;-]{+name, and "Missing" beside a machine that a job names and no library holds;+} New machine at the end
@ E3 replace
- Size line | stock and machine travel | Blank size and travel, with a check mark if it fits or a red triangle and both sizes if not
+ Size line | stock and machine travel | Size and thickness of the blank with a check mark if it fits, and the travel below it, such as "Blank 21 × 15 in, 3/4 in thick ✓" and "Travel 32 × 16 in"; both in red if it does not fit; "Travel not known" and no check mark for a machine without travel
@ E4 edit
~ Zero | stock | Top or [-bottom-]{+bottom, nine positions,+} and [-nine-]{+Pick+} [-positions;-]{+a point for any other place on the blank;+} the default is the top, front-left corner
@ E8 edit
~ Create job | - | Creates the job and setup [-A;-]{+A, or saves the change of one that exists (the button then reads Save);+} unavailable while the blank does not [-fit-]{+hold the part or does not fit, with the reason above it+}
@ E9 insert after E8
+ Name and part | model | The name of the job, which starts as that of the project, and Part to cut when the model has more than one body
@ S1 replace
- state no machine: no profile in the library → "Add your machine first" with New machine
+ state no machine: cannot come up, because the Shapeoko 3 XL ships with HackCAD and is always in the list
@ S2 edit
~ state does not fit: the blank is larger than the travel → "The blank is 40 × 15 in. The Shapeoko 3 XL can move [-33-]{+32+} × [-17-]{+16+} in."
@ S4 edit
~ state nothing to machine: the model has no machining feature → the job is made with an empty [-setup and "Add an operation from-]{+setup;+} the [-toolbar"-]{+CAM tab then says how operations are added (SCR-CAM-01.S7)+}
@ S5 insert after S4
+ state nothing to cut: the model has no body → Create job is unavailable, with the reason above it
@ I2 edit
~ Clicking a [-corner-]{+corner, an edge middle or the centre+} of the stock in the [-viewport-]{+viewport, or dragging the zero marker there,+} sets the same value as the Zero [-field-]{+field; with Pick a point any place on the blank can be clicked+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -8,8 +8,8 @@
 } left: {
-  Label("Job").bold()
-  VStack(alignment: .leading, spacing: 8) {
-    Text("No job yet. A job tells HackCAD which machine and blank you are using.").foregroundStyle(.secondary)
-    Spacer()
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Finished frame").selected()
+    TreeWidgetItem("As-cast body")
   }
-  .padding(8).frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .leading).background(.surface).border(.separator)
+  .frame(maxHeight: .infinity)
 } viewport: {
@@ -27,2 +27,10 @@
   VBoxLayout(alignment: .leading, spacing: 9) {
+    HStack(spacing: 6) {
+      FormLayout {
+        FormRow("Name:") { LineEdit("castframe") }
+        FormRow("Part to cut:") { ComboBox(items: ["Finished frame", "As-cast body"], currentText: "Finished frame") }
+      }
+      .id("E9")
+      Callout(9)
+    }
     HStack(spacing: 6) { Text("Machine").bold(); Callout(1) }
@@ -37,3 +45,3 @@
     HStack(spacing: 6) {
-      VStack { GreenLine(text: "200 × 140 mm · travel 812 × 406 mm") }.frame(maxWidth: .infinity).id("E3").ref("F-CAM-1.AC3")
+      VStack { GreenLine(text: "Blank 200 × 140 mm, 25 mm thick"); Text("Travel 812 × 406 mm") }.frame(maxWidth: .infinity).id("E3").ref("F-CAM-1.AC3")
       Callout(3)
@@ -55,3 +63,3 @@
     HStack(alignment: .center, spacing: 16) {
-      VStack(alignment: .leading, spacing: 8) { RadioButton("Top", checked: true); RadioButton("Bottom") }
+      VStack(alignment: .leading, spacing: 8) { RadioButton("Top", checked: true); RadioButton("Bottom"); PushButton("Pick a point") }
       VStack(spacing: 3) {
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Four choices describe the job. A machine that is not ready can still be used for planning, so a member can learn before the machine is measured.
+Four choices describe the job: the machine, the blank, how it is held and the zero. A machine that is not ready can still be used for planning, so a member can learn before the machine is measured.
```
