---
id: SCR-ELEC-06.CR-5
target: SCR-ELEC-06
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): the cable path is asked with buttons, thickness, smallest bend and points; mockup redrawn, without the tool Cable chain"
pins: [definition@0.12.4]
from: 3fa721e4d19e
to: 24e932c036ce
---

## Clauses

@ E6 edit
~ Cable path | the [-moving-]{+chosen+} [-cable's-]{+connection,+} [-row-]{+or the first cable that a joint moves+} | "Free cable", "Cable chain"; asked for when one end [-moves-]{+moves, with Thickness, Smallest bend and the points that the cable goes through+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -9,3 +9,3 @@
   Separator()
-  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring", checked: true); ToolButton("Cable chain"); ToolButton("Enclosure"); ToolButton("Pin map"); ToolButton("Design check")
+  ToolButton("Place module"); ToolButton("Mounting plate"); ToolButton("Wiring", checked: true); ToolButton("Enclosure"); ToolButton("Pin map"); ToolButton("Design check")
 } left: {
@@ -21,3 +21,3 @@
     TreeWidgetItem("Limit switch") { ProcessChip(process: "bought") }
-    TreeWidgetItem("Cable chain") { ProcessChip(process: "bought") }
+    TreeWidgetItem("Motor cable", expanded: true) { TreeWidgetItem("Cable chain") }
     TreeWidgetItem("Mounting plate") { ProcessChip(process: "print") }
@@ -91,3 +91,3 @@
   }
-  OtherState(when: "One end moves (planned)", width: 260) {
+  OtherState(when: "One end moves", width: 260) {
     VBoxLayout(spacing: 6) {
@@ -95,3 +95,8 @@
       HBoxLayout(spacing: 6) {
-        VBoxLayout(spacing: 7) { RadioButton("Free cable"); RadioButton("Cable chain", checked: true) }.id("E6")
+        VBoxLayout(spacing: 7) {
+          HBoxLayout(spacing: 6) { Label("Thickness").frame(width: 90); LineEdit("6 mm").frame(width: 90) }
+          HBoxLayout(spacing: 6) { Label("Smallest bend").frame(width: 90); LineEdit("25 mm").frame(width: 90) }
+          HBoxLayout(spacing: 6) { PushButton("Free cable"); PushButton("Cable chain") }
+          HBoxLayout { PushButton("Add point"); Spacer() }
+        }.id("E6")
         Callout(6); Spacer()
```
