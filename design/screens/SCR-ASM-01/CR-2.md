---
id: SCR-ASM-01.CR-2
target: SCR-ASM-01
kind: correction
version: pending
date: 2026-12-28
issue: "#102"
summary: "as built (#102): Open, Dissolve and Export assembly in the toolbar, properties of a placed part, Insert from a list instead of dragging, Use another part for a missing one"
pins: [definition@0.12.3]
from: 75dff57e3aab
to: 92d2c1335a2c
---

## Clauses

@ E1 edit
~ Assembly toolbar | fixed | Insert, New sub-assembly, {+Open, Dissolve, Export assembly; later also +}Joint, Position, Links, Motion, Explode, Interference, Print BOM
@ E9 insert after E8
+ Properties of a placed part | the chosen instance | Name, "Made from", "Position X", "Position Y", "Position Z", "Turn about X", "Turn about Y", "Turn about Z", "Placed as" with Part and Reference, "Show in the view"
@ S1 replace
- state empty: one part or none → "Drag parts here from the tree or the Library"
+ state empty: nothing is placed → "Nothing is placed yet. Choose Insert in the toolbar, or a part of the library."
@ S3 edit
~ state missing source: an instance's source cannot be found → [-grey-]{+dashed+} outline, [-red-]{+a+} triangle {+with its name, "1 missing" in the status block, +}and [-Find-]{+Use+} [-file-]{+another part in the properties+}
@ I4 edit
~ Double-clicking a [-sub-assembly-]{+sub-assembly, in the view or in the tree,+} opens it in place, with the rest [-dimmed-]{+dimmed; Esc closes it+}
@ A2 edit
~ Selected parts can be nudged along a free direction with the arrow keys, by the display [-step-]{+step, with Shift by a hundred of them; Page Up and Page Down move them up and down+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -66,2 +66,27 @@
   }
+  OtherState(when: "With a placed part chosen; Open and Dissolve are for a chosen sub-assembly", width: 420) {
+    VStack(alignment: .leading, spacing: 10) {
+      HStack(spacing: 4) { ToolButton("Open"); ToolButton("Dissolve"); ToolButton("Export assembly") }
+      HBoxLayout { Callout(9); Label("Properties") }
+      FormLayout {
+        FormRow("Name") { LineEdit("Y rail") }
+        FormRow("Made from") { Text("Y rail") }
+        FormRow("Position X") { LineEdit("0.00 mm") }
+        FormRow("Position Y") { LineEdit("-40.00 mm") }
+        FormRow("Position Z") { LineEdit("0.00 mm") }
+        FormRow("Turn about X") { LineEdit("0°") }
+        FormRow("Turn about Y") { LineEdit("0°") }
+        FormRow("Turn about Z") { LineEdit("90°") }
+        FormRow("Placed as") { ComboBox(items: ["Part", "Reference"], currentText: "Part") }
+        CheckBox("Show in the view", checked: true)
+      }
+      .id("E9")
+    }
+  }
+  OtherState(when: "A part whose source is gone", width: 420) {
+    FormLayout {
+      FormRow("Made from") { Text("Missing") }
+      FormRow("Use another part") { ComboBox(items: ["Choose…"], currentText: "Choose…") }
+    }
+  }
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Where parts are put together, joined, moved and checked.
+
+Placing, grouping and moving are built; the joints, positioning, links, motion, exploded view, interference, parts list, filters and Make it move come with their own issues. A part goes to the right of what is there and can then be dragged over the ground, nudged or given a position. A drag out of the tree or the library does not place a part yet: Insert has all parts and sub-assemblies of the project in its list, and Insert in the library places a part here while this workspace is shown. What is chosen always belongs to one sub-assembly, so that it can move and be grouped together.
```
