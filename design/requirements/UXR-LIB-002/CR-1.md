---
id: UXR-LIB-002.CR-1
target: UXR-LIB-002
kind: revision
version: pending
date: 2026-12-23
issue: "#56"
summary: "as built (#56): Insert as is a list with Insert in the Library rail's details; the mode follows the part's name on its tree row and is changed in the row's menu"
pins: [definition@0.11.2]
from: 39c6e99d04e9
to: 269699246811
---

## Clauses

@ C1 edit
~ Every inserted part MUST show its mode (Footprint, Part or Reference) [-as a chip -]on its tree [-row.-]{+row, after its name.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Members could not tell why a part was missing from the parts list. The chip answers that where they look first.
+Members could not tell why a part was missing from the parts list. The mode beside the name answers that where they look first.
```
