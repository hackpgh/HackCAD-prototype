---
id: SCR-WOOD-05.CR-2
target: SCR-WOOD-05
kind: revision
version: pending
date: 2026-12-27
issue: "#77"
summary: "as built (#77): cabinet, drawers and panel from boards"
pins: [definition@0.12.1]
from: 15ff9dc03bf0
to: 493503e70516
---

## Clauses

@ E1 edit
~ Size and stock | — | "Length", "Width", {+and the line "Made from 1 × 8" with +}the lumber stock{+ that is used+}
@ E2 edit
~ Board width | — | [-"about-]{+the widest a board may get,+} 5 1/2 [-in";-]{+in at first;+} the line under it says "4 boards, 5 1/2 in each"
@ E3 edit
~ End-grain picture | the boards | board ends with rings curving up and down in turn, {+"up" and "down" under them, +}and the line "Alternating rings keep the top flatter"
@ S2 edit
~ state no lumber stock: → "Pick a lumber stock first"{+ with a button to the shelf+}
@ I2 edit
~ drag a joint between two boards → changes their [-widths-]{+widths, no board under 1 in+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(selected: "4 boards", hint: "Drag a joint between two boards to change their widths") tools: {
+AppWindow(selected: "1 body", hint: "Drag a joint between two boards to change their widths") tools: {
   WoodTools(active: "Panel from boards")
@@ -14,3 +14,3 @@
         TreeWidgetItem("Aprons × 4") { WoodChip(process: "cut") }
-        TreeWidgetItem("Top (4 boards)") { WoodChip(process: "cut", on: true) }.selected()
+        TreeWidgetItem("Top") { WoodChip(process: "cut", on: true) }.selected()
       }
@@ -30,3 +30,3 @@
       FormRow("Width:") { LineEdit("22 in") }
-      FormRow("Stock:") { ComboBox(items: ["Walnut 4/4 (3/4 in)"], currentText: "Walnut 4/4 (3/4 in)") }
+      FormRow("Made from") { Label("Walnut 4/4") }
     }
@@ -36,3 +36,3 @@
     VStack(alignment: .leading, spacing: 4) {
-      LineEdit("about 5 1/2 in")
+      LineEdit("5 1/2 in")
       Text("4 boards, 5 1/2 in each").foregroundStyle(.secondary)
```
