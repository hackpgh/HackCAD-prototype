---
id: SCR-LIB-02.CR-2
target: SCR-LIB-02
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: 0982f08b8ff5
to: 2689a390b5f1
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -54,2 +54,4 @@
     Separator()
+    HStack(spacing: 6) { Toggle("Show travel envelope (machine references)", isOn: false).id("E9"); Callout(9) }
+    Separator()
     HStack(spacing: 6) { Text("Holes in"); Callout(7) }
```
