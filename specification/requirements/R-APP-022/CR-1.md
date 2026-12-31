---
id: R-APP-022.CR-1
target: R-APP-022
kind: revision
version: pending
date: 2026-12-30
issue: "#139"
summary: "Tutorials as built: one action at a time with a ring and an arrow, the way back from elsewhere, continue or start again; tests play the built-in tutorials (#139)"
from: 5ace90420df1
to: 64994c87183f
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Four tutorials ship with the app: a phone stand (3D print), a shelf (woodworking), an ESP32 case (electronics) and a drilled bracket (machining). Each has at most 12 steps (assumed, so that it fits in 10 minutes). Each includes a sketch, a push-pull and a change to an existing value, because these are the core of every later project. Each ends with the output that craft needs: a print file for the stand and the case, a printed plan for the shelf, and a PDF drawing for the bracket. All parts they use are included, so they run offline. A first-time member should finish one within 10 minutes.
+**Requirement.** Four tutorials ship with the app: a phone stand (3D print), a shelf (woodworking), an ESP32 case (electronics) and a drilled bracket (machining). Each has at most 12 steps (assumed, so that it fits in 10 minutes). Each includes a sketch, a push-pull and a change to an existing value, because these are the core of every later project. Each ends with the output that craft needs: a print file for the stand and the case, a printed plan for the shelf, and a PDF drawing for the bracket. They use only tools that exist: the case has no lid and no board in it, the shelf is two boards without a joint, and the two shop projects are in inches. All parts they use are included, so they run offline. A first-time member should finish one within 10 minutes.
 
```
