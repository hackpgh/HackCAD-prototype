---
id: DLG-CAM-05.CR-2
target: DLG-CAM-05
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): reliefs from depth pictures and models as one smooth body, with its limits, its own PNG and TIFF readers, JPEG through the shell, and the note that a relief is not milled yet"
pins: [definition@0.12.4]
from: 5384c6bc6365
to: 332d58c2ed86
---

## Clauses

@ E1 replace
- Source | file or model | Choose image (PNG, JPEG or TIFF) or From a model, with the view direction
+ Source | file or body | "Choose image" (PNG, JPEG or TIFF, also dropped on the view) or "From a model" with "Body" and "Seen from"; then a small picture of the heights, its name, size and "8-bit" or "16-bit", and "Save depth picture…", a PNG with 16 bits
@ E2 replace
- Width and height | image shape | Linked, so that the picture keeps its shape
+ Width and height | image shape | "Keep the shape of the picture" is ticked, and the height follows from the width; without it both are typed
@ E3 edit
~ Maximum depth and base | member | Depth of the deepest point, and the thickness left below {+it; "Stock thickness" may be left empty, and then +}it{+ is not checked+}
@ E4 edit
~ High is | member | [-White-]{+"White"+} or [-Black-]{+"Black"+}
@ E6 edit
~ Preview | [-height-]{+the+} [-field-]{+relief+} | The relief [-on-]{+where+} [-the-]{+it+} [-stock,-]{+will be,+} updated while values change
@ E7 edit
~ Create relief | - | Adds the [-body-]{+body,+} and [-the-]{+says+} [-two-]{+that+} [-operations-]{+HackCAD cannot mill it yet+}
@ E8 insert after E7
+ Place | the face that was clicked, or none | "At the origin", "On the picked face" or "Around the picked face", with a cross that leaves the face; "Direction" is "Up" or "Down"
@ S3 edit
~ state too deep: depth plus base is more than the stock → red field {+and +}"Leaves nothing below the [-carving"-]{+carving", with both thicknesses+}
@ S4 edit
~ state unreadable: the file cannot be read → "HackCAD can read PNG, JPEG and TIFF [-pictures"-]{+pictures", or what else is wrong with it, with the name of the file+}
@ S5 insert after S4
+ state from a model: → the sizes of the model, "True scale" that brings them back, and the share of the surface that is not carved because it lies under an overhang
@ S6 insert after S5
+ state rounded: the relief is more than 0.05 mm off the picture somewhere → by how much, and on what share of the area
@ I1 edit
~ entry: Relief in the CAM toolbar, {+last in the Model toolbar of every project type, or found with Search tools, +}with a[- stock-] face selected or [-not-]{+not; it opens in the Model workspace+}
@ I3 insert after I2
+ A click on a flat or a round face puts the relief there; on a round one it lies around the place of the click
@ I4 insert after I3
+ Picking the relief in the history opens the same panel with its values

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -2,3 +2,3 @@
 import "hackcad/shell"
-import "hackcad/cam"
+import "hackcad/model"
 @Screen(title: "flying toaster — HackCAD", id: "DLG-CAM-05", device: .wide)
@@ -17,13 +17,6 @@
 
-AppWindow(tab: "CAM", type: "3D print", units: "mm · 0.01", selected: "Top face of the stock selected") tools: {
-  CamTools(on: "Relief")
+AppWindow(type: "3D print", selected: "Top face of Plaque selected", hint: "Click a face to put it there · Enter adds the relief · Esc cancels") tools: {
+  PrintTools(); ToolButton("Relief", checked: true)
 } left: {
-  Label("Job").bold()
-  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 200 × 150 mm ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4)
-  VStack(alignment: .leading, spacing: 0) {
-    SetupRow(name: "Setup A · top")
-    OpRow(name: "1 Face · top", bit: "T1 · 1 in surfacing")
-    Spacer()
-  }
-  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator)
+  LeftPanel(shelves: ["Hardware", "Electronics"]) { TreeWidgetItem("Plaque").selected() }
 } viewport: {
@@ -32,17 +25,20 @@
   Label("Relief")
-  VBoxLayout(alignment: .leading, spacing: 11) {
-    HStack(spacing: 6) { Text("Source").bold(); Callout(1) }
-    VStack(alignment: .leading, spacing: 8) {
-      HStack(spacing: 10) {
-        Image("DLG-CAM-05/toaster-grey.svg").resizable().frame(width: 96, height: 66)
-        VStack(alignment: .leading, spacing: 4) { Text("toaster.png").bold(); Text("8-bit").foregroundStyle(.secondary) }
+  VBoxLayout(alignment: .leading, spacing: 9) {
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 6) { PushButton("Choose image", default: false); PushButton("From a model") }
+        HStack(spacing: 10) {
+          Image("DLG-CAM-05/toaster-grey.svg").resizable().frame(width: 96, height: 66)
+          VStack(alignment: .leading, spacing: 4) { Text("toaster.png").bold(); Text("320 × 220 pixels"); Text("8-bit").foregroundStyle(.secondary) }
+        }
+        PushButton("Save depth picture…")
       }
-      HStack(spacing: 6) { PushButton("Choose image", default: false); PushButton("From a model") }
+      .frame(maxWidth: .infinity, alignment: .leading).id("E1").ref("F-CAM-7.AC1")
+      Callout(1)
     }
-    .id("E1").ref("F-CAM-7.AC1")
-    AmberLine(text: "This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them.")
     HStack(alignment: .top, spacing: 6) {
-      FormLayout {
-        FormRow("Width:") { LineEdit("160 mm") }
-        FormRow("Height:") { LineEdit("110 mm") }
+      VStack(alignment: .leading, spacing: 6) {
+        FormLayout { FormRow("Width") { LineEdit("160 mm") } }
+        CheckBox("Keep the shape of the picture", checked: true)
+        FormLayout { FormRow("Height") { Text("110 mm") } }
       }
@@ -53,4 +49,5 @@
       FormLayout {
-        FormRow("Maximum depth:") { LineEdit("10 mm") }
-        FormRow("Base:") { LineEdit("9 mm") }
+        FormRow("Maximum depth") { LineEdit("10 mm") }
+        FormRow("Base") { LineEdit("9 mm") }
+        FormRow("Stock thickness") { LineEdit("") }
       }
@@ -65,4 +62,4 @@
       VStack(alignment: .leading, spacing: 8) {
-        SliderRow(name: "Smoothing", value: 30, text: "0.5 mm")
-        SliderRow(name: "Edge fade", value: 40, text: "2 mm")
+        SliderRow(name: "Smoothing", value: 0, text: "")
+        SliderRow(name: "Edge fade", value: 0, text: "")
       }
@@ -71,2 +68,12 @@
     }
+    HStack(alignment: .top, spacing: 6) {
+      FormLayout {
+        FormRow("Place") { Text("On the picked face") }
+        FormRow("Direction") { ComboBox(items: ["Up", "Down"], currentText: "Up") }
+      }
+      .frame(maxWidth: .infinity).id("E8")
+      Callout(8)
+    }
+    Text("This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them.")
+    Text("HackCAD has no cuts for reliefs yet: a milling job leaves it uncut. It can be printed or exported.")
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-A few choices turn a picture into a body that can be cut.
+A few choices turn a picture, or a body seen from one side, into a relief: a body that can be trimmed, joined, printed and exported. HackCAD has no cuts for reliefs yet, so a milling job leaves it uncut, and the panel and the job say so. A relief has nothing to do with the height map of a circuit board ([[DLG-CAM-06]]).
```
