---
id: SCR-SKETCH-07.CR-2
target: SCR-SKETCH-07
kind: correction
version: pending
date: 2026-12-31
issue: "#106"
summary: "As built (#106): Linked is built; a loop is named by the step it comes from; chains in the tree and the history say the words on hover; the interface sketch panel has a field Per side and a swap arrow beside Cuts it"
pins: [definition@0.12.4]
from: c6ff0c53caae
to: 908327c2b9df
---

## Clauses

@ E1 edit
~ Chain chip | "Linked · Hole pattern in Plate" | [-on-]{+beside+} the [-instance,-]{+drawing of the selected instance in the view;+} in the tree and in the [-history;-]{+history a small chain on its row and its step, with the same words on hover;+} a click goes to the source
@ E2 replace
- Unlink | on the chip's menu and the instance's right-click menu | turns the instance into a normal copy
+ Unlink | Unlink, Go to its source, Place again… | on the right-click menu of the instance in the tree, in the history and in the view; Unlink turns the instance into a normal copy, Place again… moves, turns or mirrors it
@ S2 edit
~ state source broken: the source cannot be solved → the instance keeps its last shape; the chip [-turns-]{+and+} [-red-]{+the chains turn red,+} with the reason{+ after the words+}
@ A1 edit
~ the chip reads "Linked sketch, source Hole pattern in [-Plate"-]{+Plate", and with S2 the reason after it+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -27,6 +27,6 @@
     HStack(spacing: 6) {
-      VStack(spacing: 0) { MenuRow(text: "Unlink", on: true) }.frame(width: 110).background(.surface).border(.separator).shadow(radius: 3).id("E2")
+      VStack(spacing: 0) { MenuRow(text: "Go to its source"); MenuRow(text: "Place again…"); MenuRow(text: "Unlink", on: true) }.frame(width: 150).background(.surface).border(.separator).shadow(radius: 3).id("E2")
       Callout(2)
     }
-    .position(x: 634, y: 210)
+    .position(x: 654, y: 236)
   }
```
