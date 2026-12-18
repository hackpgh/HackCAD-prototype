---
id: SCR-MODEL-03.CR-3
target: SCR-MODEL-03
kind: correction
version: 0.10.1
date: 2026-12-17
issue: "#38"
summary: "as built (#38): the history bar's button in the mockup is Hide step pictures"
pins: [definition@0.5.0]
from: 56f325d2764e
to: c9cd4bc33488
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -55,3 +55,3 @@
   Spacer()
-  ToolButton("Hide pictures", checked: true)
+  ToolButton("Hide step pictures", checked: true)
 }
```
