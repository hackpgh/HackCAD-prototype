---
id: A-LIB-1.CR-2
target: A-LIB-1
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: The space library and the shapes of parts (#354)
from: 286411972ba5
to: 0390639b185b
---

## Clauses

@ P9 insert after P8
+ provides: the space library — the shared parts read in the background with a local copy, requests and approval, earlier versions, suggestions and samples
@ P10 insert after P9
+ provides: shapes — the outline of a part seen from the top, the front or the side, with its rules, for a sketch
@ U5 insert after U4
+ uses A-KERN-1 — the outline and edges of a built part seen from a side

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 A part is inserted as a Reference (a ghost, left out of the bill of materials and exports), a Part (a real body) or a Footprint (a real part that also cuts the host). Connectors found under the pointer drive the snap and the proposed joint.
+
+The same component reads and writes the space folder and turns a part into a shape for a sketch, so the window holds no rule about either.
```
