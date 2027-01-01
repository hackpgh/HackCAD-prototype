---
id: SCR-ELEC-04.CR-4
target: SCR-ELEC-04
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): in the tree the linked chip has a row of its own under the board, where its words have room"
pins: [definition@0.12.4]
from: 508fc26fecf6
to: 6a8ad61981c0
---

## Clauses

@ E1 edit
~ Linked chip | "Linked · KiCad" | violet with a small lock, on the panel and [-beside the board -]in the [-tree;-]{+tree on a row of its own under the board;+} hovering shows the path of the file, when it was saved and the last change

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -15,3 +15,5 @@
   TreeWidget {
-    TreeWidgetItem("Controller board") { Chip2(text: "Linked · KiCad", color: .purple, width: 94) }.selected()
+    TreeWidgetItem("Controller board", expanded: true) {
+      TreeWidgetItem("") { Chip2(text: "Linked · KiCad", color: .purple, width: 94) }
+    }.selected()
     TreeWidgetItem("Enclosure base") { ProcessChip(process: "print") }
```
