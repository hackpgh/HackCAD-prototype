---
id: SCR-MODEL-13.CR-5
target: SCR-MODEL-13
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: c7919532290b
to: 48debc974b08
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -31,2 +31,4 @@
       FormLayout {
+        FormRow("Follow face") { Text("not in the panel yet").font(.caption).foregroundStyle(.secondary); Callout(6) }.id("E6")
+        FormRow("Guide curves") { Text("Loft: not in the panel yet").font(.caption).foregroundStyle(.secondary); Callout(8) }.id("E8")
         FormRow("Circle Ø") { LineEdit("2 mm").state(.focused); Callout(7) }.id("E7")
```
