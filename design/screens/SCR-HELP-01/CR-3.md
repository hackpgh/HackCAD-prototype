---
id: SCR-HELP-01.CR-3
target: SCR-HELP-01
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: f5b9173c2b2d
to: 6d8678be2141
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -32,2 +32,5 @@
   .frame(height: 866)
+  At(x: 1000, y: 842) {
+    HStack(spacing: 6) { Callout(3); Label("1 step to check").id("E3") }
+  }
   At(x: 258, y: 736) {
```
