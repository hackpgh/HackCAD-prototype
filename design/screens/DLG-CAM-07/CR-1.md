---
id: DLG-CAM-07.CR-1
target: DLG-CAM-07
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: "Board milling as built (#100): a board comes from the files of its layers through a panel of its own, Import copper layers; the isolation is changed in the panel and worked out at once, narrow gaps are listed with their widths and one button names the bit or depth that fits; what needs a board drawn in HackCAD and the height map are marked as not built"
pins: [definition@0.12.4]
from: 9d947e488605
to: b6ddfa594b38
---

## Clauses

@ meta.status
- draft
+ active
@ meta.maturity
- stub
+ draft
@ meta.kind
- ~
+ Panel
@ meta.serves
- ~
+ [F-CAM-8]
@ meta.satisfies
- ~
+ [F-CAM-8.AC1, F-CAM-8.AC5]
@ E1 replace
- TODO element | content source | behaviour
+ Files of the board | files | A row each for "Top copper", "Bottom copper", "Holes" and "Board outline" with "Choose a file…" or the file's name and a cross that leaves the layer out; "The bottom is drawn as seen from below" once a bottom is chosen; "Unit of the files" when a file does not name one; "Thickness" (1.6 mm), "Copper" (0.035 mm) and "Machine"
@ E2 insert after E1
+ What the files hold | files | The size of the board, how many pieces of copper each side has and the holes counted by size, before anything is made
@ E3 insert after E2
+ Findings | files | What is wrong, by layer and place, such as an outline that is not closed; what is only worth knowing stands below it
@ E4 insert after E3
+ Make the job | - | Puts the board into the project and plans the isolation, the holes and the outline in their order; off while E3 names something wrong or files are missing
@ S1 replace
- state TODO: condition → what is shown
+ state no files: → "Choose the board outline, and the copper of one side or of both."
@ I1 replace
- entry: TODO
+ entry: Import copper layers in the CAM toolbar; Escape cancels
@ A1 insert after I1
+ The findings are read out when they change

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,49 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "night-light — HackCAD", id: "DLG-CAM-07", device: .wide)
+
+AppWindow(tab: "CAM", type: "Electronics", units: "mm · 0.01", hint: "The size below tells whether the unit is right") tools: {
+  CamTools(); ToolButton("Import copper layers")
+} left: {
+  Label("Job").bold()
+  Text("No job yet").foregroundStyle(.secondary).padding(.horizontal, 6)
+  Spacer()
+} viewport: {
+  Viewport(picture: "SCR-CAM-05/board.svg", cube: "shared/cube-top.svg")
+} right: {
+  Label("Import copper layers")
+  VBoxLayout(alignment: .leading, spacing: 10) {
+    HStack(spacing: 6) { Text("Files of the board").bold(); Callout(1) }
+    FormLayout {
+      FormRow("Top copper:") { HStack(spacing: 4) { PushButton("top.svg"); Text("×") } }
+      FormRow("Bottom copper:") { PushButton("Choose a file…") }
+      FormRow("Holes:") { HStack(spacing: 4) { PushButton("holes.dxf"); Text("×") } }
+      FormRow("Board outline:") { HStack(spacing: 4) { PushButton("outline.svg"); Text("×") } }
+      FormRow("Unit of the files:") { ComboBox("Millimetres") }
+      FormRow("Thickness:") { LineEdit("1.6 mm") }
+      FormRow("Copper:") { LineEdit("0.035 mm") }
+      FormRow("Machine:") { ComboBox("Shapeoko 3 XL") }
+    }
+    .id("E1").ref("F-CAM-8.AC1")
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 4) {
+        Text("60 × 40 mm")
+        Text("14 pieces of copper on the top")
+        Text("Holes: 12 × 0.9 mm, 30 × 1 mm")
+      }
+      .frame(maxWidth: .infinity, alignment: .leading).id("E2")
+      Callout(2)
+    }
+    Spacer()
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading) { RedLine(text: "The board outline is not closed. A gap of 0.3 mm is at 12, 40. Close it in the program that made the file.") }.frame(maxWidth: .infinity).id("E3").ref("F-CAM-8.AC5")
+      Callout(3)
+    }
+    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Make the job", default: true).id("E4"); Callout(4) }
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Case")
+  RollbackBar()
+}
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-TODO — what this screen is for.
+A board drawn in another program becomes a part with copper on it, and a job in one action. Every value the files do not hold is asked here, with the usual one filled in, and the size is shown so that a wrong unit is seen before anything is cut.
+
+The files stay as they are: the project keeps what was read. A changed file is imported again as a new board.
```
