---
id: A-CAM-1.CR-2
target: A-CAM-1
kind: correction
version: pending
date: 2026-12-30
issue: "#92"
summary: "as built (#92): one operation for each step of the history, an outline that waits for the other side, the published or typed depth of a pass, own offsets in place of Clipper2, fewer tabs where four do not fit, and the controls of the panel and the setup list"
from: 425ac700f647
to: d0236fe556a1
---

## Clauses

@ P1 replace
- provides: `toolpath(job, setup, operation)` — moves with feed and spindle speed, as a cancellable job; not built
+ provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for pockets and contours

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Toolpaths for pockets, profiles and V-carving come from Clipper2 polygon offsets. Relief and 3D finishing use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).
+Toolpaths for pockets and outlines come from offsets that the engine works out itself from the lines and arcs of the shape; every offset is measured from the edge of the part, so errors do not add up, and no library is needed. V-carving is not built yet. Relief and 3D finishing use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).
 
```
