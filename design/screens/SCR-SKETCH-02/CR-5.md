---
id: SCR-SKETCH-02.CR-5
target: SCR-SKETCH-02
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: b9ff348602ee
to: 1f38b099a960
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -21,2 +21,9 @@
 } right: {
+  HStack(spacing: 6) { Label("Name").frame(width: 50); LineEdit("Sketch: pod side").id("E7"); Callout(7) }
+  VStack(alignment: .leading, spacing: 5) {
+    HStack(spacing: 6) { Text("Polygon").bold(); Callout(8) }
+    HStack(spacing: 6) { Label("Sides").frame(width: 50); PushButton("−"); LineEdit("6").frame(width: 50); PushButton("+") }
+    HStack(spacing: 6) { Label("Width").frame(width: 50); LineEdit("40") }
+  }
+  .padding(5).background(.surface).border(.separator).cornerRadius(3).id("E8")
   HStack(spacing: 6) { Label("Constraints (10)").bold().id("E1"); Callout(1) }
```
