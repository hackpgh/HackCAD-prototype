---
id: R-XCH-006.CR-1
target: R-XCH-006
kind: correction
version: 0.20.6
date: 2026-12-21
issue: "#53"
summary: "as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads"
from: f5e7d2beecd2
to: 830ca5ed2f49
---

## Clauses

@ C3 edit
~ A-DOC-1 MUST add the import as one command and one "Import" step per{+ occurrence, in its product's+} part, so that one undo removes it and later features can be built on it.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Until assemblies exist (stage S12), the occurrences are separate bodies at their positions. After that they become instances. AP203 is assumed, because many older files use it.
+Until assemblies exist (stage S12), the occurrences are separate bodies at their positions, each with its own "Import" step in the part of its product; the geometry of a product is stored once. After that they become instances. AP203 is assumed, because many older files use it.
 
```
