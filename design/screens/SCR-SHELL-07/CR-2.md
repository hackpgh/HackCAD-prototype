---
id: SCR-SHELL-07.CR-2
target: SCR-SHELL-07
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: d8f54144c2b8
to: d821dc9348b0
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -22,3 +22,6 @@
 } viewport: {
-  VStack { Viewport(picture: "SCR-SHELL-07/viewport.svg", cube: "shared/cube-iso.svg") }.id("E2").ref("F-VIEW-3.AC1")
+  ZStack(alignment: .top) {
+    VStack { Viewport(picture: "SCR-SHELL-07/viewport.svg", cube: "shared/cube-iso.svg") }.id("E2").ref("F-VIEW-3.AC1")
+    HStack(spacing: 6) { Text("Section on").bold().padding(5).background(.surface).border(.blue).cornerRadius(10).id("E6"); Callout(6) }.padding(10)
+  }
 } right: {
```
