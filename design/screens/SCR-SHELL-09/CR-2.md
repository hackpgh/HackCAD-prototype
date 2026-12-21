---
id: SCR-SHELL-09.CR-2
target: SCR-SHELL-09
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: 08e610160f96
to: 4d8988684075
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -36,3 +36,4 @@
       Text("Glowing").font(.headline)
-      HStack(spacing: 4) { Swatch(color: "#ffe9a8", name: "Warm white"); Swatch(color: "#ff6b5e", name: "Red") }
+      HStack(spacing: 4) { Swatch(color: "#ffe9a8", name: "Warm white", current: true); Swatch(color: "#ff6b5e", name: "Red") }
+      HStack(spacing: 8) { Label("Brightness"); LineEdit("60 %"); Label("Colour"); LineEdit("Warm white"); Callout(4) }.id("E4")
     }
```
