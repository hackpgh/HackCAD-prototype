---
id: A-CAM-1.CR-6
target: A-CAM-1
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): reliefs from depth pictures and models as one smooth body, with its limits, its own PNG and TIFF readers, JPEG through the shell, and the note that a relief is not milled yet"
from: a35de68da89f
to: 1b4c9d3563aa
---

## Clauses

@ P1 edit
~ provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for every cut from above with a flat, a pointed or a drilling bit, pin holes included, and for the isolation of a circuit board; not for [-reliefs-]{+reliefs, which a job names as left uncut+}
@ P5 replace
- provides: height fields — from images, models and meshes; not built
+ provides: reliefs — the commands `add_carved_relief` and `edit_carved_relief`, which make a body from a depth picture, flat or round a cylinder or a cone; the view `depths_of_model`, which makes a depth picture of a body or an imported mesh beside the rebuild, and `depths_of_relief`, which gives back the one that a relief was made from; a job does not cut them yet

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Toolpaths for pockets and outlines come from offsets that the engine works out itself from the lines and arcs of the shape; every offset is measured from the edge of the part, so errors do not add up, and no library is needed. A V-carve follows the middles of the largest circles that fit between the edges of the shape, and the size of each circle says how deep the bit goes there. Holes are drilled, bored round and round, tapped or sunk from their axis and width in the model. Relief and 3D finishing use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).
+Toolpaths for pockets and outlines come from offsets that the engine works out itself from the lines and arcs of the shape; every offset is measured from the edge of the part, so errors do not add up, and no library is needed. A V-carve follows the middles of the largest circles that fit between the edges of the shape, and the size of each circle says how deep the bit goes there. Holes are drilled, bored round and round, tapped or sunk from their axis and width in the model. A relief is a body in the model, made by the module `carving`; it has nothing to do with the height map of a circuit board, which corrects the depth of an isolation cut. Cutting a relief and 3D finishing are not built: they will use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).
 
```
