---
id: R-VIEW-007.CR-3
target: R-VIEW-007
kind: correction
version: pending
date: 2026-12-28
issue: "#107"
summary: "as built (#107): vertices and edges come before faces when clicking through"
from: 8265dd7f41c8
to: a566cac68bff
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-A face with a colour of its own has the colour of its body in x-ray. A section cuts in every mode. The bottom view leaves out its ghost edges in x-ray and wireframe, which show every edge anyway. A tool that asks for a face or an edge takes the first one under the pointer in x-ray and wireframe too; only selecting goes on to what is behind.
+A face with a colour of its own has the colour of its body in x-ray. A section cuts in every mode. The bottom view leaves out its ghost edges in x-ray and wireframe, which show every edge anyway. In x-ray and wireframe the vertices and edges close to the pointer come first, hidden ones too, then the faces from the front to the back. A tool that asks for a face or an edge takes the first one under the pointer in x-ray and wireframe too; only selecting goes on to what is behind.
 
```
