---
id: SCR-MODEL-08.CR-3
target: SCR-MODEL-08
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: c6feecccde97
to: 770db81e05e8
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -64,2 +64,3 @@
       }
+      HStack(spacing: 6) { Text("Pattern from a part: not in the panel yet").font(.caption).foregroundStyle(.secondary).id("E8"); Callout(8) }
       Spacer()
```
