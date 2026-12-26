---
id: SCR-WOOD-02.CR-2
target: SCR-WOOD-02
kind: revision
version: pending
date: 2026-12-26
issue: "#75"
summary: "as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile"
pins: [definition@0.12.1]
from: 882f7f46864a
to: 0d4df4441924
---

## Clauses

@ S4 insert after S2
+ state made: the finished part is selected → its arrow stays on it, and Properties names its stock, its finished size and its grain
@ I2 edit
~ drag on the sheet from a corner → the rectangle; on a board, drag along [-it-]{+it; sizes typed without a drag → the rectangle starts at the sheet's corner+}
@ I4 insert after I3
+ the step is opened again in the history → the same panel with its sizes and grain, on the saw it was cut with

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -11,6 +11,3 @@
     Tab("Parts") {
-      TreeWidget {
-        TreeWidgetItem("Stock: Plywood, 3/4 in")
-        TreeWidgetItem("Part 1").selected()
-      }
+      Label("No parts yet")
     }
@@ -36,3 +33,7 @@
   VBoxLayout(spacing: 12) {
-    StepCard(title: "Cut from stock", done: ["1 Pick the stock"], now: "2 Draw the outline", next: ["3 Name the part"])
+    StepCard(title: "Cut from stock", done: ["1 Pick the stock", "2 Draw the outline"], now: "3 Name the part", next: [])
+    VStack(alignment: .leading, spacing: 4) {
+      Text("Plywood, 3/4 in (birch)").bold()
+      Text("0.71 in thick").foregroundStyle(.secondary)
+    }
     HStack(spacing: 8) { Text("Grain").bold(); Callout(3) }
@@ -49,2 +50,3 @@
       Text("The saw turns this much wood into dust at each cut").foregroundStyle(.secondary)
+      Text("Parts keep their grain direction on the sheet").foregroundStyle(.secondary)
     }
@@ -56,3 +58,3 @@
 } history: {
-  Step(label: "Stock: plywood"); Step(label: "Cut: Part 1 · preview", state: "active"); RollbackBar()
+  RollbackBar()
 }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Cutting a part should feel like marking out a sheet: two sizes and which way the grain runs.
+
+**As built (#75).** The step card counts three steps; once the rectangle is drawn, "3 Name the part" is the current one. The stock is named with its real thickness, as on its card. Dashed lines beside the rectangle show the wood the saw takes. Under the saw cut a line says whether parts keep their grain direction on the sheet. The part appears in the tree and the history when it is made, not while it is drawn.
```
