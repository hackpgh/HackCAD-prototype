---
id: SCR-ELEC-02.CR-7
target: SCR-ELEC-02
kind: correction
version: pending
date: 2026-12-31
issue: "#118"
summary: "as built (#118): what to do with the traces of a part that was moved"
pins: [definition@0.12.4]
from: 5740a82083af
to: 2aa667067318
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-In the running app a part that is dragged keeps its traces where they are; stretching them is the next step (S5). Until then, Delete and re-route for the net, or Delete and then Assist, draws them to the new place.
+In the running app a part that is dragged keeps its traces where they are; stretching them is the next step (S5). Until then, delete the traces that no longer fit and click Assist, or draw them again with Delete and re-route.
 
```
