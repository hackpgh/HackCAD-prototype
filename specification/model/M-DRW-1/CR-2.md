---
id: M-DRW-1.CR-2
target: M-DRW-1
kind: correction
version: pending
date: 2026-12-28
issue: "#85"
summary: "as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table"
from: a3187e9c7493
to: e87a294050d3
---

## Clauses

@ F6 edit
~ dimensions: list<Dimension> — each in one view, with anchors on persistent names of edges and corners, the model dimensions it came from, its turn, where its label [-stands and-]{+stands,+} the value it measured [-last-]{+last, and the tolerance it was given when it exists only on the sheet+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-The lines of a view are never stored: they are computed from the bodies. Notes, datum labels and tolerance frames are not stored yet.
+The lines of a view are never stored: they are computed from the bodies. A dimension that comes from the model takes its tolerance from there each time. Notes, datum labels and tolerance frames are not stored yet.
```
