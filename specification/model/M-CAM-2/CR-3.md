---
id: M-CAM-2.CR-3
target: M-CAM-2
kind: revision
version: pending
date: 2027-01-01
issue: "#98"
summary: "As built (#98): reliefs from depth pictures and models as one smooth body, with its limits, its own PNG and TIFF readers, JPEG through the shell, and the note that a relief is not milled yet"
from: 64bfd58ee1ea
to: 8964d81f40eb
---

## Clauses

@ F10 edit
~ operation.geometry: list<PersistentRef> — faces and edges of the body that is cut; board layers [-and a height field -]come with their [-operations-]{+operation+}
@ F12 delete
- heightField: map · optional — image, size, maximum depth, base thickness, polarity and smoothing

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The plan for cutting something. A job picks a machine and stock; each setup is one way the stock is held (side, zero, pins); each operation is one tool doing one thing (SRC-15#p57). Toolpaths are computed and not stored. The geometry can be model features, the layers of a board, or a height field made from a depth map.
+The plan for cutting something. A job picks a machine and stock; each setup is one way the stock is held (side, zero, pins); each operation is one tool doing one thing (SRC-15#p57). Toolpaths are computed and not stored. The geometry can be model features, the layers of a board, or, once reliefs are milled, a relief. The depth picture of a relief is not kept here but in its step in the model (M-FEAT-1), with its size, depth, base, polarity and smoothing.
```
