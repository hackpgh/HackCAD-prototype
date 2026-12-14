---
id: SCR-SHELL-02.CR-2
target: SCR-SHELL-02
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup updated
pins: [definition@0.3.0]
from: 8d0073e42793
to: c18199887801
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -13,5 +13,5 @@
       TreeWidget {
-        TreeWidgetItem("Side panel L") { ProcessChip(process: "wood") }
-        TreeWidgetItem("Side panel R") { ProcessChip(process: "wood") }
-        TreeWidgetItem("Shelf × 3") { ProcessChip(process: "wood") }.selected()
+        TreeWidgetItem("Side panel L") { ProcessChip(process: "cut") }
+        TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
+        TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut", on: true) }.selected()
         TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
@@ -30,3 +30,3 @@
   VBoxLayout(spacing: 10) {
-    StepCard(title: "Dado joint", done: ["1 Pick the side panel", "2 Pick the shelf"], now: "3 Set the depth")
+    StepCard(title: "Dado joint", done: ["1 Pick the joint", "2 Pick the side panel", "3 Pick the shelf"], now: "4 Set the depth")
     FormLayout {
```
