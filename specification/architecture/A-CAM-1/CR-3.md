---
id: A-CAM-1.CR-3
target: A-CAM-1
kind: correction
version: pending
date: 2026-12-30
issue: "#93"
summary: "as built (#93): paths for facing, holes, countersinks, engraving and V-carves"
from: d0236fe556a1
to: 74bb167cdae9
---

## Clauses

@ P1 edit
~ provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for [-pockets-]{+every cut from above with a flat, a pointed or a drilling bit; not for pin holes, reliefs+} and [-contours-]{+circuit boards+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Toolpaths for pockets and outlines come from offsets that the engine works out itself from the lines and arcs of the shape; every offset is measured from the edge of the part, so errors do not add up, and no library is needed. V-carving is not built yet. Relief and 3D finishing use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).
+Toolpaths for pockets and outlines come from offsets that the engine works out itself from the lines and arcs of the shape; every offset is measured from the edge of the part, so errors do not add up, and no library is needed. A V-carve follows the middles of the largest circles that fit between the edges of the shape, and the size of each circle says how deep the bit goes there. Holes are drilled, bored round and round, tapped or sunk from their axis and width in the model. Relief and 3D finishing use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).
 
```
