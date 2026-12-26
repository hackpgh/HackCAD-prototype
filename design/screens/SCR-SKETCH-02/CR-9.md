---
id: SCR-SKETCH-02.CR-9
target: SCR-SKETCH-02
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: a8f224f1e365
to: 1f4fe9ea48f9
---

## Clauses

@ meta.satisfies
- [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8, F-SKT-2.AC10, F-SKT-10.AC4, F-SKT-10.AC5]
+ [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8, F-SKT-2.AC10, F-SKT-10.AC4, F-SKT-10.AC5, F-SKT-10.AC6, F-SKT-2.AC11]

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -25,3 +25,3 @@
     HStack(spacing: 6) { Label("Sides").frame(width: 50); PushButton("−"); LineEdit("6").frame(width: 50); PushButton("+") }
-    HStack(spacing: 6) { Label("Width").frame(width: 50); LineEdit("40") }
+    HStack(spacing: 6) { Label("Width").frame(width: 50); LineEdit("40").frame(width: 80) }
     HStack(spacing: 6) { Label("Angle").frame(width: 50); LineEdit("30°").frame(width: 80); PushButton("Turn") }
```
