---
id: F-VIEW-2.CR-1
target: F-VIEW-2
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: default display, per workspace choice and picking hidden items made measurable as built"
from: d731ffb480d3
to: b51b024265f2
---

## Clauses

@ AC4 insert after AC3
+ A project opens shaded with edges; each workspace keeps its own mode while the project is open, the mode is not saved with the project, and the current mode is checked in the View menu (UC-1).
@ AC5 insert after AC4
+ In x-ray and wireframe, repeated clicks at the same place select one item further back each time, from the front to the back and round again (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**Change.** The model can be shown shaded, shaded with edges, as a wireframe or as an x-ray. The current mode is always visible. Changing it affects only what is on screen, never the model, the selection or an export.
+**Change.** The model can be shown shaded, shaded with edges, as a wireframe or as an x-ray. Shaded with edges is the start, each workspace keeps its own mode while the project is open, and the current mode is always visible. Changing it affects only what is on screen, never the model, the selection or an export.
 
```
