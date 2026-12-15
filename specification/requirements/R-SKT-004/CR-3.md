---
id: R-SKT-004.CR-3
target: R-SKT-004
kind: correction
version: 0.8.6
date: 2026-12-15
issue: 161
summary: "as built (#161): TC-1 does not judge times in the simulator"
from: a99fc45ee802
to: 2f9a2c3d3dac
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -14,2 +14,2 @@
 
-In a build with sanitizers or without optimisation the times are printed and the test is skipped, since such times say nothing about the budget.
+In a build with sanitizers or without optimisation the times are printed and the test is skipped, since such times say nothing about the budget. In the iPadOS simulator they are printed and neither judged nor recorded, for the same reason.
```
