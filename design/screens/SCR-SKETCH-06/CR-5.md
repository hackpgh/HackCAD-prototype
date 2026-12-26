---
id: SCR-SKETCH-06.CR-5
target: SCR-SKETCH-06
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: eaade12ed686
to: 51c75c70a421
---

## Clauses

@ meta.satisfies
- [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-APP-6.AC1, F-APP-6.AC6]
+ [F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-APP-6.AC1, F-APP-6.AC6, F-SKT-10.AC6]

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -40,2 +40,3 @@
     .position(x: 150, y: 586)
+    HStack(spacing: 4) { Label("Anchor"); ComboBox(items: ["Centre of the outline"], currentText: "Centre of the outline").frame(width: 190); PushButton("Rotate 90°"); PushButton("Mirror"); PushButton("OK", default: true); Callout(6) }.padding(6).background(.surface).border(.separator).id("E6").position(x: 600, y: 650)
   }
@@ -43,4 +44,2 @@
   Label("Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it")
-  HStack(spacing: 4) { Label("Anchor"); ComboBox(items: ["Centre of the outline"], currentText: "Centre of the outline"); PushButton("Rotate 90°"); PushButton("Mirror"); PushButton("OK", default: true) }.id("E6")
-  Callout(6)
 } right: {
```
