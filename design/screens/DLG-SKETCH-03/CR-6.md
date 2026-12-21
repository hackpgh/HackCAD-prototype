---
id: DLG-SKETCH-03.CR-6
target: DLG-SKETCH-03
kind: clarification
version: 0.16.7
date: 2026-12-21
issue: "#307"
summary: "design audit (#307): E clauses tagged in the mockups; a flow for each use case of a built feature"
pins: [definition@0.11.1]
from: a43e9f0e6964
to: 39553f36bbe7
---

## Clauses

(none)

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -18,2 +18,3 @@
       HStack(spacing: 6) { PushButton("Remove another rule instead ▾").frame(maxWidth: .infinity).id("E6"); Callout(6) }
+      HStack(spacing: 6) { Text("Looking for other ways…").font(.caption).foregroundStyle(.secondary).id("E7"); Callout(7) }
       HStack(spacing: 6) { PushButton("Keep 60").frame(maxWidth: .infinity).id("E4"); Callout(4) }
```
